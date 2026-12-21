#ifndef SPELL_CHECKER_H
#define SPELL_CHECKER_H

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
	bool IsAvailable() const { return fHunspell != nullptr; }

	bool CheckWord(const std::string& word);
	std::vector<std::string> Suggest(const std::string& word);
	void AddUserWord(const std::string& word);

private:
	void LoadUserDict();
	void SaveUserWordToFile(const std::string& word);
	std::string UserDictPath() const;

	Hunspell* fHunspell;
	std::unordered_set<std::string> fUserWords;
	std::unordered_map<std::string, bool> fCache;
};

#endif // SPELL_CHECKER_H
