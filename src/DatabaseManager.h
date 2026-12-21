#ifndef DATABASE_MANAGER_H
#define DATABASE_MANAGER_H

#include <cstdint>
#include <sqlite3.h>
#include <string>
#include <vector>

struct NotebookInfo {
	int64_t id;
	std::string name;
};

struct NoteData {
	int64_t id;
	int64_t notebookId;
	std::string title;
	std::string body;
};

struct NoteSummary {
	int64_t id;
	int64_t notebookId;
	std::string title;
	std::string snippet;
	bool pinned;
};

struct TagInfo {
	std::string name;
	int32_t count;
};

class DatabaseManager {
public:
	DatabaseManager();
	~DatabaseManager();

	bool Open();
	void Close();

	std::vector<NotebookInfo> GetNotebooks();
	int64_t GetOrCreateNotebook(const std::string& name);
	int64_t CreateNotebook(const std::string& name);
	bool RenameNotebook(int64_t id, const std::string& newName);
	bool DeleteNotebook(int64_t id);
	std::string GetNotebookName(int64_t id);

	int64_t CreateNote(int64_t notebookId, const std::string& title, const std::string& body);
	bool UpdateNote(int64_t id, const std::string& title, const std::string& body);
	bool TogglePinNote(int64_t id);
	bool MoveNote(int64_t noteId, int64_t targetNotebookId);
	int64_t DuplicateNote(int64_t id);
	bool MoveNoteToTrash(int64_t id);
	bool RestoreNote(int64_t id);
	bool EmptyTrash();
	std::vector<NoteSummary> GetTrashNotes();
	int32_t CountTrashNotes();
	bool DeleteNote(int64_t id);
	bool GetNote(int64_t id, NoteData& outNote);
	std::vector<NoteSummary> SearchNotes(int64_t notebookId, const std::string& query);
	std::vector<TagInfo> GetAllTags();
	std::vector<NoteSummary> SearchNotesByTag(const std::string& tag);
	std::vector<NoteSummary> FindNotesByTitle(const std::string& title);
	std::vector<NoteSummary> FindBacklinks(int64_t excludeId, const std::string& title);

private:
	void InitSchema();
	static std::string MakeSnippet(const std::string& body);

	sqlite3* fDb;
};

#endif // DATABASE_MANAGER_H
