#include "SpellChecker.h"

#include <Autolock.h>
#include <Catalog.h>
#include <Directory.h>
#include <FindDirectory.h>
#include <LocaleRoster.h>
#include <Message.h>
#include <OS.h>
#include <Path.h>
#include <String.h>
#include <UTF8.h>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <hunspell.hxx>

SpellChecker::SpellChecker()
	: fLock("spell_locker"),
	  fHunspell(nullptr),
	  fIso88592(false)
{
}

SpellChecker::~SpellChecker()
{
	BAutolock lock(fLock);
	delete fHunspell;
	fHunspell = nullptr;
}

bool SpellChecker::IsAvailable()
{
	BAutolock lock(fLock);
	return fHunspell != nullptr;
}

std::string SpellChecker::UserDictPath() const
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK)
		return "";
	path.Append("Tanka");
	create_directory(path.Path(), 0755);
	path.Append("user_dict.txt");
	return path.Path();
}

void SpellChecker::LoadUserDict()
{
	fUserWords.clear();
	std::string path = UserDictPath();
	if (path.empty())
		return;
	std::ifstream in(path);
	std::string line;
	while (std::getline(in, line)) {
		while (!line.empty() && (line.back() == '\r' || line.back() == '\n' || line.back() == ' '))
			line.pop_back();
		if (!line.empty())
			fUserWords.insert(line);
	}
}

void SpellChecker::SaveUserWordToFile(const std::string& word)
{
	std::string path = UserDictPath();
	if (path.empty())
		return;
	std::ofstream out(path, std::ios::app);
	if (out.is_open())
		out << word << "\n";
}

static std::string Utf8ToDictEncoding(const std::string& utf8, bool isIso88592)
{
	if (!isIso88592 || utf8.empty())
		return utf8;
	int32 srcLen = static_cast<int32>(utf8.size());
	int32 dstLen = srcLen * 2 + 4;
	std::string out(dstLen, '\0');
	int32 state = 0;
	if (convert_from_utf8(B_ISO2_CONVERSION, utf8.data(), &srcLen, &out[0], &dstLen, &state) == B_OK) {
		out.resize(dstLen);
		return out;
	}
	return utf8;
}

static std::string DictEncodingToUtf8(const std::string& raw, bool isIso88592)
{
	if (!isIso88592 || raw.empty())
		return raw;
	int32 srcLen = static_cast<int32>(raw.size());
	int32 dstLen = srcLen * 4 + 4;
	std::string out(dstLen, '\0');
	int32 state = 0;
	if (convert_to_utf8(B_ISO2_CONVERSION, raw.data(), &srcLen, &out[0], &dstLen, &state) == B_OK) {
		out.resize(dstLen);
		return out;
	}
	return raw;
}

void SpellChecker::InitForLanguage(const std::string& langSetting)
{
	std::string lang = langSetting;
	if (lang == "auto" || lang.empty()) {
		BCatalog* cat = BLocaleRoster::Default()->GetCatalog();
		BString catLang;
		if (cat != nullptr && cat->GetLanguage(&catLang) == B_OK && catLang.StartsWith("pl")) {
			lang = "pl";
		} else {
			BMessage prefLangs;
			if (BLocaleRoster::Default()->GetPreferredLanguages(&prefLangs) == B_OK) {
				const char* firstLang = nullptr;
				if (prefLangs.FindString("language", 0, &firstLang) == B_OK && firstLang != nullptr
					&& BString(firstLang).StartsWith("pl")) {
					lang = "pl";
				}
			}
		}
	}

	const char* affPath = "/boot/system/data/hunspell/en_US.aff";
	const char* dicPath = "/boot/system/data/hunspell/en_US.dic";
	if (lang == "pl") {
		affPath = "/boot/system/data/hunspell/pl_PL.aff";
		dicPath = "/boot/system/data/hunspell/pl_PL.dic";
	}

	Hunspell* loaded = nullptr;
	bool iso2 = false;
	FILE* f = fopen(dicPath, "rb");
	if (f != nullptr) {
		fclose(f);
		loaded = new Hunspell(affPath, dicPath);
		const char* enc = loaded->get_dic_encoding();
		iso2 = (enc != nullptr && (strcasecmp(enc, "ISO8859-2") == 0 || strcasecmp(enc, "ISO-8859-2") == 0));
	}

	BAutolock lock(fLock);
	delete fHunspell;
	fHunspell = loaded;
	fIso88592 = iso2;
	fCache.clear();
	LoadUserDict();
	if (fHunspell != nullptr) {
		for (const auto& w : fUserWords)
			fHunspell->add(Utf8ToDictEncoding(w, fIso88592));
	}
}

int32 SpellChecker::AsyncThreadFunc(void* data)
{
	AsyncInitArgs* args = static_cast<AsyncInitArgs*>(data);
	args->self->InitForLanguage(args->langSetting);
	if (args->target.IsValid())
		args->target.SendMessage(args->doneWhat);
	delete args;
	return 0;
}

void SpellChecker::InitAsync(const std::string& langSetting, BMessenger target, uint32 doneWhat)
{
	AsyncInitArgs* args = new AsyncInitArgs{ this, langSetting, target, doneWhat };
	thread_id tid = spawn_thread(AsyncThreadFunc, "tanka_spell_loader", B_LOW_PRIORITY, args);
	if (tid >= 0) {
		resume_thread(tid);
	} else {
		AsyncThreadFunc(args);
	}
}

bool SpellChecker::CheckWord(const std::string& word)
{
	BAutolock lock(fLock);
	if (fHunspell == nullptr || word.size() <= 1)
		return true;
	if (fUserWords.count(word) > 0)
		return true;

	auto it = fCache.find(word);
	if (it != fCache.end())
		return it->second;

	bool ok = fHunspell->spell(Utf8ToDictEncoding(word, fIso88592));
	if (fCache.size() > 8000)
		fCache.clear();
	fCache[word] = ok;
	return ok;
}

std::vector<std::string> SpellChecker::Suggest(const std::string& word)
{
	BAutolock lock(fLock);
	if (fHunspell == nullptr || word.empty())
		return {};
	auto rawList = fHunspell->suggest(Utf8ToDictEncoding(word, fIso88592));
	std::vector<std::string> res;
	res.reserve(rawList.size());
	for (const auto& item : rawList)
		res.push_back(DictEncodingToUtf8(item, fIso88592));
	return res;
}

void SpellChecker::AddUserWord(const std::string& word)
{
	BAutolock lock(fLock);
	if (word.empty())
		return;
	fUserWords.insert(word);
	fCache[word] = true;
	if (fHunspell != nullptr)
		fHunspell->add(Utf8ToDictEncoding(word, fIso88592));
	SaveUserWordToFile(word);
}
