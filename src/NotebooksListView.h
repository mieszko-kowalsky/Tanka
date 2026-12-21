#ifndef NOTEBOOKS_LIST_VIEW_H
#define NOTEBOOKS_LIST_VIEW_H

#include <ListView.h>

class NotebooksListView : public BListView {
public:
	NotebooksListView(const char* name, uint32 renameMsg, uint32 exportMdMsg,
		uint32 exportTkaMsg, uint32 deleteMsg, uint32 dropNoteMsg, uint32 emptyTrashMsg);

	void MouseDown(BPoint where) override;
	void MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage) override;
	void Draw(BRect updateRect) override;
	void MessageReceived(BMessage* msg) override;

private:
	uint32 fRenameMsg;
	uint32 fExportMdMsg;
	uint32 fExportTkaMsg;
	uint32 fDeleteMsg;
	uint32 fDropNoteMsg;
	uint32 fEmptyTrashMsg;
	int32 fDropHoverIndex;
};

#endif // NOTEBOOKS_LIST_VIEW_H
