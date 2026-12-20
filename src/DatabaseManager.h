#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include <sqlite3.h>
#include <cstdint>
#include <string>
#include <vector>

struct NotebookInfo {
	int64_t id;
	std::string name;
};

struct NoteSummary {
	int64_t id;
	int64_t notebookId;
	std::string title;
	std::string snippet;
	bool pinned;
};

struct NoteData {
	int64_t id;
	int64_t notebookId;
	std::string title;
	std::string body;
};

class DatabaseManager {
public:
	DatabaseManager();
	~DatabaseManager();

	bool Open();
	void Close();

	int64_t CreateNotebook(const std::string& name);
	int64_t GetOrCreateNotebook(const std::string& name);
	bool RenameNotebook(int64_t id, const std::string& newName);
	bool DeleteNotebook(int64_t id);
	std::vector<NotebookInfo> GetNotebooks();
	std::string GetNotebookName(int64_t id);

	int64_t CreateNote(int64_t notebookId, const std::string& title, const std::string& body);
	bool UpdateNote(int64_t id, const std::string& title, const std::string& body);
	bool TogglePinNote(int64_t id);
	bool MoveNote(int64_t noteId, int64_t targetNotebookId);
	int64_t DuplicateNote(int64_t id);
	bool DeleteNote(int64_t id);
	bool GetNote(int64_t id, NoteData& outNote);
	std::vector<NoteSummary> SearchNotes(int64_t notebookId = 0, const std::string& query = "");

private:
	void InitSchema();
	static std::string MakeSnippet(const std::string& body);
	sqlite3* fDb;
};

#endif // DATABASE_MANAGER_H
