#include "ExportManager.h"

#include <Directory.h>
#include <File.h>
#include <Path.h>
#include <String.h>

static BString SanitizeName(const std::string& raw, const char* fallback)
{
	BString name(raw.empty() ? "" : raw.c_str());
	name.Trim();
	if (name.IsEmpty())
		name = fallback;

	name.ReplaceAll("/", "_");
	name.ReplaceAll(":", "_");
	name.ReplaceAll("\n", " ");
	return name;
}

static int32 ExportSingleNotebook(DatabaseManager& db, int64_t nbId, const BPath& parentDir)
{
	BPath nbDir(parentDir);
	BString folderName = SanitizeName(db.GetNotebookName(nbId), "Notatnik");
	nbDir.Append(folderName.String());
	create_directory(nbDir.Path(), 0755);

	auto notes = db.SearchNotes(nbId, "");
	int32 exported = 0;

	for (const auto& summary : notes) {
		NoteData data;
		if (!db.GetNote(summary.id, data))
			continue;

		BString fallback;
		fallback.SetToFormat("Notatka_%lld", (long long)data.id);
		BString fileName = SanitizeName(data.title, fallback.String());
		fileName << ".md";

		BPath filePath(nbDir);
		filePath.Append(fileName.String());

		BString content;
		content << "# " << data.title.c_str() << "\n\n" << data.body.c_str() << "\n";

		BFile file(filePath.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
		if (file.InitCheck() == B_OK) {
			file.Write(content.String(), content.Length());
			++exported;
		}
	}

	return exported;
}

int32 ExportManager::ExportNotebookToDir(DatabaseManager& db, int64_t notebookId,
	const entry_ref& dirRef)
{
	BPath baseDir(&dirRef);
	if (baseDir.InitCheck() != B_OK)
		return 0;

	if (notebookId > 0)
		return ExportSingleNotebook(db, notebookId, baseDir);

	// Dla widoku "Wszystkie notatki" tworzymy katalog Tanka_Eksport z podfolderami dla każdego notatnika
	baseDir.Append("Tanka_Eksport");
	create_directory(baseDir.Path(), 0755);

	int32 totalExported = 0;
	for (const auto& nb : db.GetNotebooks())
		totalExported += ExportSingleNotebook(db, nb.id, baseDir);

	return totalExported;
}

#include <Message.h>

int32 ExportManager::ExportToTankaFile(DatabaseManager& db, int64_t notebookId,
	const entry_ref& dirRef, const char* fileName)
{
	BPath filePath(&dirRef);
	if (filePath.InitCheck() != B_OK)
		return 0;

	BString name(fileName ? fileName : "kopia.tka");
	if (!name.EndsWith(".tka"))
		name << ".tka";
	filePath.Append(name.String());

	BMessage archive('tkbk');
	archive.AddString("format", "TANKA_BACKUP_V1");

	auto notes = db.SearchNotes(notebookId, "");
	int32 count = 0;

	for (const auto& summary : notes) {
		NoteData data;
		if (!db.GetNote(summary.id, data))
			continue;

		std::string nbName = db.GetNotebookName(data.notebookId);
		BMessage noteMsg('tkn0');
		noteMsg.AddString("notebook", nbName.c_str());
		noteMsg.AddString("title", data.title.c_str());
		noteMsg.AddString("body", data.body.c_str());

		archive.AddMessage("note", &noteMsg);
		++count;
	}

	BFile file(filePath.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() != B_OK || archive.Flatten(&file) != B_OK)
		return -1;

	return count;
}

int32 ExportManager::ImportFromTankaFile(DatabaseManager& db, const entry_ref& fileRef)
{
	BFile file(&fileRef, B_READ_ONLY);
	if (file.InitCheck() != B_OK)
		return -1;

	BMessage archive;
	if (archive.Unflatten(&file) != B_OK)
		return -1;

	const char* fmt = nullptr;
	if (archive.FindString("format", &fmt) != B_OK || BString(fmt) != "TANKA_BACKUP_V1")
		return -1;

	int32 imported = 0;
	BMessage noteMsg;
	for (int32 i = 0; archive.FindMessage("note", i, &noteMsg) == B_OK; ++i) {
		const char* nbName = nullptr;
		const char* title = nullptr;
		const char* body = nullptr;

		noteMsg.FindString("notebook", &nbName);
		noteMsg.FindString("title", &title);
		noteMsg.FindString("body", &body);

		int64_t nbId = (nbName && nbName[0]) ? db.GetOrCreateNotebook(nbName) : 1;
		if (db.CreateNote(nbId, title ? title : "Zaimportowana notatka", body ? body : "") > 0)
			++imported;
	}

	return imported;
}

bool ExportManager::ExportNoteToFile(DatabaseManager& db, int64_t noteId,
	const entry_ref& dirRef, const char* fileName)
{
	NoteData data;
	if (!db.GetNote(noteId, data))
		return false;

	BPath filePath(&dirRef);
	if (filePath.InitCheck() != B_OK)
		return false;

	BString name(fileName ? fileName : "note.md");
	if (!name.IEndsWith(".md"))
		name << ".md";
	filePath.Append(name.String());

	BString content;
	content << "# " << data.title.c_str() << "\n\n" << data.body.c_str() << "\n";

	BFile file(filePath.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() != B_OK)
		return false;

	file.Write(content.String(), content.Length());
	return true;
}
