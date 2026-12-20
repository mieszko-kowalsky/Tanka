#ifndef NOTES_LIST_VIEW_H
#define NOTES_LIST_VIEW_H

#include "DatabaseManager.h"
#include <ListView.h>

class NotesListView : public BListView {
public:
	NotesListView(const char* name, DatabaseManager& db,
		uint32 pinMsg, uint32 duplicateMsg, uint32 moveMsg,
		uint32 exportNoteMsg, uint32 deleteMsg);

	void MouseDown(BPoint where) override;
	bool InitiateDrag(BPoint point, int32 index, bool wasSelected) override;

private:
	DatabaseManager& fDb;
	uint32 fPinMsg;
	uint32 fDuplicateMsg;
	uint32 fMoveMsg;
	uint32 fExportNoteMsg;
	uint32 fDeleteMsg;
};

#endif // NOTES_LIST_VIEW_H
