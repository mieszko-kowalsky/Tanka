#include "DatabaseManager.h"

#include <Directory.h>
#include <FindDirectory.h>
#include <Path.h>
#include <algorithm>
#include <cctype>
#include <map>
#include <set>
#include <sstream>

DatabaseManager::DatabaseManager()
	: fDb(nullptr)
{
}

DatabaseManager::~DatabaseManager()
{
	Close();
}

bool DatabaseManager::Open()
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK)
		return false;

	path.Append("Tanka");
	create_directory(path.Path(), 0755);
	path.Append("tanka.db");

	if (sqlite3_open(path.Path(), &fDb) != SQLITE_OK)
		return false;

	InitSchema();
	return true;
}

void DatabaseManager::Close()
{
	if (fDb != nullptr) {
		sqlite3_close(fDb);
		fDb = nullptr;
	}
}

void DatabaseManager::InitSchema()
{
	const char* sql =
		"CREATE TABLE IF NOT EXISTS notebooks ("
		"  id INTEGER PRIMARY KEY AUTOINCREMENT,"
		"  name TEXT NOT NULL UNIQUE"
		");"
		"INSERT INTO notebooks (name) SELECT 'Ogólne' WHERE NOT EXISTS (SELECT 1 FROM notebooks);"
		"CREATE TABLE IF NOT EXISTS notes ("
		"  id INTEGER PRIMARY KEY AUTOINCREMENT,"
		"  notebook_id INTEGER NOT NULL DEFAULT 1,"
		"  title TEXT NOT NULL,"
		"  body TEXT NOT NULL,"
		"  updated_at DATETIME DEFAULT CURRENT_TIMESTAMP"
		");"
		"CREATE VIRTUAL TABLE IF NOT EXISTS notes_fts USING fts5("
		"  title, body, content='notes', content_rowid='id'"
		");"
		"CREATE TRIGGER IF NOT EXISTS notes_ai AFTER INSERT ON notes BEGIN "
		"  INSERT INTO notes_fts(rowid, title, body) VALUES (new.id, new.title, new.body);"
		"END;"
		"CREATE TRIGGER IF NOT EXISTS notes_ad AFTER DELETE ON notes BEGIN "
		"  INSERT INTO notes_fts(notes_fts, rowid, title, body) VALUES('delete', old.id, old.title, old.body);"
		"END;"
		"CREATE TRIGGER IF NOT EXISTS notes_au AFTER UPDATE ON notes BEGIN "
		"  INSERT INTO notes_fts(notes_fts, rowid, title, body) VALUES('delete', old.id, old.title, old.body);"
		"  INSERT INTO notes_fts(rowid, title, body) VALUES (new.id, new.title, new.body);"
		"END;";

	sqlite3_exec(fDb, sql, nullptr, nullptr, nullptr);
	sqlite3_exec(fDb, "ALTER TABLE notes ADD COLUMN pinned INTEGER DEFAULT 0;", nullptr, nullptr, nullptr);
	sqlite3_exec(fDb, "ALTER TABLE notes ADD COLUMN deleted INTEGER DEFAULT 0;", nullptr, nullptr, nullptr);
}

std::string DatabaseManager::MakeSnippet(const std::string& body)
{
	std::string out;
	out.reserve(90);
	for (char c : body) {
		if (c == '#' || c == '*' || c == '`' || c == '>')
			continue;
		if (c == '\n' || c == '\r' || c == '\t') {
			if (!out.empty() && out.back() != ' ')
				out.push_back(' ');
		} else {
			out.push_back(c);
		}
		if (out.size() >= 85)
			break;
	}
	return out;
}

int64_t DatabaseManager::GetOrCreateNotebook(const std::string& name)
{
	sqlite3_stmt* stmt = nullptr;
	int64_t id = -1;
	if (sqlite3_prepare_v2(fDb, "SELECT id FROM notebooks WHERE name = ?;", -1, &stmt, nullptr) == SQLITE_OK) {
		sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
		if (sqlite3_step(stmt) == SQLITE_ROW)
			id = sqlite3_column_int64(stmt, 0);
		sqlite3_finalize(stmt);
	}
	if (id > 0)
		return id;
	return CreateNotebook(name);
}

int64_t DatabaseManager::CreateNotebook(const std::string& name)
{
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb, "INSERT OR IGNORE INTO notebooks (name) VALUES (?);", -1, &stmt, nullptr) != SQLITE_OK)
		return -1;
	sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_step(stmt);
	sqlite3_finalize(stmt);
	return sqlite3_last_insert_rowid(fDb);
}

bool DatabaseManager::RenameNotebook(int64_t id, const std::string& newName)
{
	if (id <= 0 || newName.empty())
		return false;
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb, "UPDATE OR IGNORE notebooks SET name = ? WHERE id = ?;", -1, &stmt, nullptr) != SQLITE_OK)
		return false;
	sqlite3_bind_text(stmt, 1, newName.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_int64(stmt, 2, id);
	bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
	sqlite3_finalize(stmt);
	return ok;
}

bool DatabaseManager::DeleteNotebook(int64_t id)
{
	if (id <= 0)
		return false;
	sqlite3_stmt* stmt = nullptr;
	sqlite3_prepare_v2(fDb, "DELETE FROM notes WHERE notebook_id = ?;", -1, &stmt, nullptr);
	sqlite3_bind_int64(stmt, 1, id);
	sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	sqlite3_prepare_v2(fDb, "DELETE FROM notebooks WHERE id = ?;", -1, &stmt, nullptr);
	sqlite3_bind_int64(stmt, 1, id);
	bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
	sqlite3_finalize(stmt);
	return ok;
}

std::string DatabaseManager::GetNotebookName(int64_t id)
{
	if (id <= 0)
		return "Wszystkie_notatki";
	sqlite3_stmt* stmt = nullptr;
	std::string name = "Notatnik";
	if (sqlite3_prepare_v2(fDb, "SELECT name FROM notebooks WHERE id = ?;", -1, &stmt, nullptr) == SQLITE_OK) {
		sqlite3_bind_int64(stmt, 1, id);
		if (sqlite3_step(stmt) == SQLITE_ROW) {
			const char* n = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
			if (n && n[0]) name = n;
		}
		sqlite3_finalize(stmt);
	}
	return name;
}

std::vector<NotebookInfo> DatabaseManager::GetNotebooks()
{
	std::vector<NotebookInfo> list;
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb, "SELECT id, name FROM notebooks ORDER BY id ASC;", -1, &stmt, nullptr) != SQLITE_OK)
		return list;

	while (sqlite3_step(stmt) == SQLITE_ROW) {
		NotebookInfo nb;
		nb.id = sqlite3_column_int64(stmt, 0);
		const char* n = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
		nb.name = n ? n : "Notatnik";
		list.push_back(nb);
	}
	sqlite3_finalize(stmt);
	return list;
}

int64_t DatabaseManager::CreateNote(int64_t notebookId, const std::string& title, const std::string& body)
{
	sqlite3_stmt* stmt = nullptr;
	const char* sql = "INSERT INTO notes (notebook_id, title, body) VALUES (?, ?, ?);";
	if (sqlite3_prepare_v2(fDb, sql, -1, &stmt, nullptr) != SQLITE_OK)
		return -1;

	sqlite3_bind_int64(stmt, 1, notebookId > 0 ? notebookId : 1);
	sqlite3_bind_text(stmt, 2, title.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 3, body.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_step(stmt);
	sqlite3_finalize(stmt);
	return sqlite3_last_insert_rowid(fDb);
}

bool DatabaseManager::UpdateNote(int64_t id, const std::string& title, const std::string& body)
{
	sqlite3_stmt* stmt = nullptr;
	const char* sql = "UPDATE notes SET title = ?, body = ?, updated_at = CURRENT_TIMESTAMP WHERE id = ?;";
	if (sqlite3_prepare_v2(fDb, sql, -1, &stmt, nullptr) != SQLITE_OK)
		return false;

	sqlite3_bind_text(stmt, 1, title.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 2, body.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_int64(stmt, 3, id);
	bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
	sqlite3_finalize(stmt);
	return ok;
}

bool DatabaseManager::TogglePinNote(int64_t id)
{
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb, "UPDATE notes SET pinned = CASE WHEN pinned = 1 THEN 0 ELSE 1 END WHERE id = ?;", -1, &stmt, nullptr) != SQLITE_OK)
		return false;
	sqlite3_bind_int64(stmt, 1, id);
	bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
	sqlite3_finalize(stmt);
	return ok;
}

bool DatabaseManager::MoveNote(int64_t noteId, int64_t targetNotebookId)
{
	if (targetNotebookId <= 0)
		return false;
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb, "UPDATE notes SET notebook_id = ?, updated_at = CURRENT_TIMESTAMP WHERE id = ?;", -1, &stmt, nullptr) != SQLITE_OK)
		return false;
	sqlite3_bind_int64(stmt, 1, targetNotebookId);
	sqlite3_bind_int64(stmt, 2, noteId);
	bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
	sqlite3_finalize(stmt);
	return ok;
}

int64_t DatabaseManager::DuplicateNote(int64_t id)
{
	NoteData orig;
	if (!GetNote(id, orig))
		return -1;
	return CreateNote(orig.notebookId, orig.title + " (copy)", orig.body);
}

bool DatabaseManager::DeleteNote(int64_t id)
{
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb, "DELETE FROM notes WHERE id = ?;", -1, &stmt, nullptr) != SQLITE_OK)
		return false;
	sqlite3_bind_int64(stmt, 1, id);
	bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
	sqlite3_finalize(stmt);
	return ok;
}

bool DatabaseManager::GetNote(int64_t id, NoteData& outNote)
{
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb, "SELECT id, notebook_id, title, body FROM notes WHERE id = ?;", -1, &stmt, nullptr) != SQLITE_OK)
		return false;
	sqlite3_bind_int64(stmt, 1, id);

	bool found = false;
	if (sqlite3_step(stmt) == SQLITE_ROW) {
		outNote.id = sqlite3_column_int64(stmt, 0);
		outNote.notebookId = sqlite3_column_int64(stmt, 1);
		const char* t = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
		const char* b = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
		outNote.title = t ? t : "";
		outNote.body = b ? b : "";
		found = true;
	}
	sqlite3_finalize(stmt);
	return found;
}

std::vector<NoteSummary> DatabaseManager::SearchNotes(int64_t notebookId, const std::string& query)
{
	std::vector<NoteSummary> res;
	sqlite3_stmt* stmt = nullptr;

	if (query.empty()) {
		if (notebookId > 0) {
			if (sqlite3_prepare_v2(fDb,
				"SELECT id, notebook_id, title, substr(body, 1, 90), COALESCE(pinned, 0) FROM notes "
				"WHERE notebook_id = ? AND COALESCE(deleted, 0) = 0 ORDER BY pinned DESC, updated_at DESC;",
				-1, &stmt, nullptr) != SQLITE_OK)
				return res;
			sqlite3_bind_int64(stmt, 1, notebookId);
		} else {
			if (sqlite3_prepare_v2(fDb,
				"SELECT id, notebook_id, title, substr(body, 1, 90), COALESCE(pinned, 0) FROM notes "
				"WHERE COALESCE(deleted, 0) = 0 ORDER BY pinned DESC, updated_at DESC;",
				-1, &stmt, nullptr) != SQLITE_OK)
				return res;
		}
	} else {
		std::string ftsQuery;
		std::istringstream qStream(query);
		std::string word;
		while (qStream >> word) {
			std::string cleanW;
			for (char ch : word) {
				if (ch != '"' && ch != '*')
					cleanW.push_back(ch);
			}
			if (!cleanW.empty()) {
				if (!ftsQuery.empty()) ftsQuery += " OR ";
				ftsQuery += "\"" + cleanW + "\"*";
			}
		}
		if (ftsQuery.empty()) ftsQuery = "\"\"*";

		if (notebookId > 0) {
			if (sqlite3_prepare_v2(fDb,
				"SELECT n.id, n.notebook_id, n.title, substr(n.body, 1, 90), COALESCE(n.pinned, 0) "
				"FROM notes n JOIN notes_fts f ON n.id = f.rowid "
				"WHERE n.notebook_id = ? AND COALESCE(n.deleted, 0) = 0 AND notes_fts MATCH ? "
				"ORDER BY n.pinned DESC, rank;", -1, &stmt, nullptr) != SQLITE_OK)
				return res;
			sqlite3_bind_int64(stmt, 1, notebookId);
			sqlite3_bind_text(stmt, 2, ftsQuery.c_str(), -1, SQLITE_TRANSIENT);
		} else {
			if (sqlite3_prepare_v2(fDb,
				"SELECT n.id, n.notebook_id, n.title, substr(n.body, 1, 90), COALESCE(n.pinned, 0) "
				"FROM notes n JOIN notes_fts f ON n.id = f.rowid "
				"WHERE COALESCE(n.deleted, 0) = 0 AND notes_fts MATCH ? "
				"ORDER BY n.pinned DESC, rank;", -1, &stmt, nullptr) != SQLITE_OK)
				return res;
			sqlite3_bind_text(stmt, 1, ftsQuery.c_str(), -1, SQLITE_TRANSIENT);
		}
	}

	while (sqlite3_step(stmt) == SQLITE_ROW) {
		int64_t id = sqlite3_column_int64(stmt, 0);
		int64_t nbId = sqlite3_column_int64(stmt, 1);
		const char* title = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
		const char* snip = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
		bool isPinned = (sqlite3_column_int(stmt, 4) != 0);
		res.push_back({ id, nbId, title ? title : "", snip ? snip : "", isPinned });
	}
	sqlite3_finalize(stmt);
	return res;
}

static std::set<std::string> ExtractTagsFromBody(const std::string& body)
{
	std::set<std::string> tags;
	std::istringstream stream(body);
	std::string line;
	bool inCode = false;

	while (std::getline(stream, line)) {
		if (line.rfind("```", 0) == 0) {
			inCode = !inCode;
			continue;
		}
		if (inCode)
			continue;

		for (size_t i = 0; i < line.size(); ++i) {
			if (line[i] == '#') {
				if (i > 0 && !std::isspace(static_cast<unsigned char>(line[i - 1])))
					continue;
				if (i + 1 >= line.size() || line[i + 1] == '#' || std::isspace(static_cast<unsigned char>(line[i + 1])))
					continue;

				size_t end = i + 1;
				while (end < line.size()) {
					unsigned char c = static_cast<unsigned char>(line[end]);
					if (std::isalnum(c) || c == '_' || c == '-' || c >= 0x80)
						++end;
					else
						break;
				}
				if (end > i + 1) {
					std::string tag = line.substr(i + 1, end - (i + 1));
					for (char& ch : tag) {
						if (static_cast<unsigned char>(ch) < 0x80)
							ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
					}
					tags.insert(tag);
					i = end - 1;
				}
			}
		}
	}
	return tags;
}

std::vector<TagInfo> DatabaseManager::GetAllTags()
{
	std::map<std::string, int32_t> counts;
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb, "SELECT body FROM notes WHERE COALESCE(deleted, 0) = 0;", -1, &stmt, nullptr) == SQLITE_OK) {
		while (sqlite3_step(stmt) == SQLITE_ROW) {
			const char* b = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
			if (b != nullptr) {
				auto noteTags = ExtractTagsFromBody(b);
				for (const auto& t : noteTags)
					counts[t]++;
			}
		}
		sqlite3_finalize(stmt);
	}

	std::vector<TagInfo> res;
	for (const auto& kv : counts)
		res.push_back({ kv.first, kv.second });
	return res;
}

std::vector<NoteSummary> DatabaseManager::SearchNotesByTag(const std::string& tag)
{
	std::vector<NoteSummary> res;
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb,
		"SELECT id, notebook_id, title, substr(body, 1, 90), COALESCE(pinned, 0), body FROM notes WHERE COALESCE(deleted, 0) = 0 "
		"ORDER BY pinned DESC, updated_at DESC;", -1, &stmt, nullptr) != SQLITE_OK)
		return res;

	std::string needle = tag;
	for (char& ch : needle) {
		if (static_cast<unsigned char>(ch) < 0x80)
			ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
	}

	while (sqlite3_step(stmt) == SQLITE_ROW) {
		int64_t id = sqlite3_column_int64(stmt, 0);
		int64_t nbId = sqlite3_column_int64(stmt, 1);
		const char* title = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
		const char* snip = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
		bool isPinned = (sqlite3_column_int(stmt, 4) != 0);
		const char* body = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));

		if (body != nullptr) {
			auto noteTags = ExtractTagsFromBody(body);
			if (noteTags.count(needle) > 0)
				res.push_back({ id, nbId, title ? title : "", snip ? snip : "", isPinned });
		}
	}
	sqlite3_finalize(stmt);
	return res;
}

std::vector<NoteSummary> DatabaseManager::FindNotesByTitle(const std::string& title)
{
	std::vector<NoteSummary> res;
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb,
		"SELECT id, notebook_id, title, substr(body, 1, 90), COALESCE(pinned, 0) FROM notes "
		"WHERE COALESCE(deleted, 0) = 0 AND lower(trim(title)) = lower(trim(?)) ORDER BY pinned DESC, updated_at DESC;",
		-1, &stmt, nullptr) == SQLITE_OK) {
		sqlite3_bind_text(stmt, 1, title.c_str(), -1, SQLITE_TRANSIENT);
		while (sqlite3_step(stmt) == SQLITE_ROW) {
			int64_t id = sqlite3_column_int64(stmt, 0);
			int64_t nbId = sqlite3_column_int64(stmt, 1);
			const char* t = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
			const char* s = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
			bool pin = (sqlite3_column_int(stmt, 4) != 0);
			res.push_back({ id, nbId, t ? t : "", s ? s : "", pin });
		}
		sqlite3_finalize(stmt);
	}
	return res;
}

bool DatabaseManager::MoveNoteToTrash(int64_t id)
{
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb, "UPDATE notes SET deleted = 1, pinned = 0, updated_at = CURRENT_TIMESTAMP WHERE id = ?;", -1, &stmt, nullptr) != SQLITE_OK)
		return false;
	sqlite3_bind_int64(stmt, 1, id);
	bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
	sqlite3_finalize(stmt);
	return ok;
}

bool DatabaseManager::RestoreNote(int64_t id)
{
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb, "UPDATE notes SET deleted = 0, updated_at = CURRENT_TIMESTAMP WHERE id = ?;", -1, &stmt, nullptr) != SQLITE_OK)
		return false;
	sqlite3_bind_int64(stmt, 1, id);
	bool ok = (sqlite3_step(stmt) == SQLITE_DONE);
	sqlite3_finalize(stmt);
	return ok;
}

bool DatabaseManager::EmptyTrash()
{
	return sqlite3_exec(fDb, "DELETE FROM notes WHERE COALESCE(deleted, 0) = 1;", nullptr, nullptr, nullptr) == SQLITE_OK;
}

int32_t DatabaseManager::CountTrashNotes()
{
	sqlite3_stmt* stmt = nullptr;
	int32_t cnt = 0;
	if (sqlite3_prepare_v2(fDb, "SELECT COUNT(*) FROM notes WHERE COALESCE(deleted, 0) = 1;", -1, &stmt, nullptr) == SQLITE_OK) {
		if (sqlite3_step(stmt) == SQLITE_ROW)
			cnt = sqlite3_column_int(stmt, 0);
		sqlite3_finalize(stmt);
	}
	return cnt;
}

std::vector<NoteSummary> DatabaseManager::GetTrashNotes()
{
	std::vector<NoteSummary> res;
	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb,
		"SELECT id, notebook_id, title, substr(body, 1, 90), 0 FROM notes "
		"WHERE COALESCE(deleted, 0) = 1 ORDER BY updated_at DESC;", -1, &stmt, nullptr) != SQLITE_OK)
		return res;

	while (sqlite3_step(stmt) == SQLITE_ROW) {
		int64_t id = sqlite3_column_int64(stmt, 0);
		int64_t nbId = sqlite3_column_int64(stmt, 1);
		const char* title = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
		const char* snip = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
		res.push_back({ id, nbId, title ? title : "", snip ? snip : "", false });
	}
	sqlite3_finalize(stmt);
	return res;
}

std::vector<NoteSummary> DatabaseManager::FindBacklinks(int64_t excludeId, const std::string& title)
{
	std::vector<NoteSummary> res;
	if (title.empty())
		return res;

	std::string needle = "[[" + title + "]]";
	for (char& ch : needle) {
		if (static_cast<unsigned char>(ch) < 0x80)
			ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
	}

	sqlite3_stmt* stmt = nullptr;
	if (sqlite3_prepare_v2(fDb,
		"SELECT id, notebook_id, title, substr(body, 1, 90), COALESCE(pinned, 0), body FROM notes "
		"WHERE COALESCE(deleted, 0) = 0 AND id != ? ORDER BY updated_at DESC;", -1, &stmt, nullptr) != SQLITE_OK)
		return res;

	sqlite3_bind_int64(stmt, 1, excludeId);

	while (sqlite3_step(stmt) == SQLITE_ROW) {
		int64_t id = sqlite3_column_int64(stmt, 0);
		int64_t nbId = sqlite3_column_int64(stmt, 1);
		const char* t = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
		const char* snip = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
		bool isPinned = (sqlite3_column_int(stmt, 4) != 0);
		const char* bodyRaw = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
		std::string bodyLower = bodyRaw ? bodyRaw : "";
		for (char& ch : bodyLower) {
			if (static_cast<unsigned char>(ch) < 0x80)
				ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
		}
		if (bodyLower.find(needle) != std::string::npos) {
			res.push_back({ id, nbId, t ? t : "", snip ? snip : "", isPinned });
		}
	}
	sqlite3_finalize(stmt);
	return res;
}
