#ifndef NOTES_LIST_VIEW_H
#define NOTES_LIST_VIEW_H

#include "DatabaseManager.h"
#include <ListView.h>

class NotesListView : public BListView {
public:
	NotesListView(const char* name, DatabaseManager& db,
		uint32 pinMsg, uint32 duplicateMsg, uint32 moveMsg,
		uint32 exportNoteMsg, uint32 exportHtmlMsg, uint32 exportPdfMsg, uint32 deleteMsg, uint32 restoreMsg);

	void SetTrashMode(bool inTrash) { fInTrash = inTrash; }
	void MouseDown(BPoint where) override;
	void KeyDown(const char* bytes, int32 numBytes) override;
	bool InitiateDrag(BPoint point, int32 index, bool wasSelected) override;

private:
	DatabaseManager& fDb;
	uint32 fPinMsg;
	uint32 fDuplicateMsg;
	uint32 fMoveMsg;
	uint32 fExportNoteMsg;
	uint32 fExportHtmlMsg;
	uint32 fExportPdfMsg;
	uint32 fDeleteMsg;
	uint32 fRestoreMsg;
	bool fInTrash;
};

#endif // NOTES_LIST_VIEW_H
