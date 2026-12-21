#ifndef EXPORT_MANAGER_H
#define EXPORT_MANAGER_H

#include "DatabaseManager.h"
#include <Entry.h>
#include <SupportDefs.h>

class ExportManager {
public:
	static int32 ExportNotebookToDir(DatabaseManager& db, int64_t notebookId,
		const entry_ref& dirRef);

	static int32 ExportToTankaFile(DatabaseManager& db, int64_t notebookId,
		const entry_ref& dirRef, const char* fileName);

	static int32 ImportFromTankaFile(DatabaseManager& db, const entry_ref& fileRef);

	static bool ExportNoteToFile(DatabaseManager& db, int64_t noteId,
		const entry_ref& dirRef, const char* fileName);

	static bool ExportNoteToHtml(DatabaseManager& db, int64_t noteId,
		const entry_ref& dirRef, const char* fileName);

	static bool ExportNoteToPdf(DatabaseManager& db, int64_t noteId,
		const entry_ref& dirRef, const char* fileName);
};

#endif // EXPORT_MANAGER_H
