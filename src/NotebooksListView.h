#ifndef NOTEBOOKS_LIST_VIEW_H
#define NOTEBOOKS_LIST_VIEW_H

#include <ListView.h>

class NotebooksListView : public BListView {
public:
	NotebooksListView(const char* name, uint32 renameMsg, uint32 exportMdMsg,
		uint32 exportTkaMsg, uint32 deleteMsg);
	void MouseDown(BPoint where) override;

private:
	uint32 fRenameMsg;
	uint32 fExportMdMsg;
	uint32 fExportTkaMsg;
	uint32 fDeleteMsg;
};

#endif // NOTEBOOKS_LIST_VIEW_H
