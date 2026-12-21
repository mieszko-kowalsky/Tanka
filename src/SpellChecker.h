#ifndef SPELL_CHECKER_H
#define SPELL_CHECKER_H

#include <Locker.h>
#include <Messenger.h>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class Hunspell;

class SpellChecker {
public:
	SpellChecker();
	~SpellChecker();

	void InitForLanguage(const std::string& langSetting);
	void InitAsync(const std::string& langSetting, BMessenger target, uint32 doneWhat);
	bool IsAvailable();

	bool CheckWord(const std::string& word);
	std::vector<std::string> Suggest(const std::string& word);
	void AddUserWord(const std::string& word);

private:
	struct AsyncInitArgs {
		SpellChecker* self;
		std::string langSetting;
		BMessenger target;
		uint32 doneWhat;
	};

	static int32 AsyncThreadFunc(void* data);
	void LoadUserDict();
	void SaveUserWordToFile(const std::string& word);
	std::string UserDictPath() const;

	BLocker fLock;
	Hunspell* fHunspell;
	bool fIso88592;
	std::unordered_set<std::string> fUserWords;
	std::unordered_map<std::string, bool> fCache;
};

#endif // SPELL_CHECKER_H
