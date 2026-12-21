#ifndef QUICK_SWITCHER_WINDOW_H
#define QUICK_SWITCHER_WINDOW_H

#include "DatabaseManager.h"
#include <Messenger.h>
#include <Window.h>
#include <vector>

class BListView;
class BTextControl;

class QuickSwitcherWindow : public BWindow {
public:
	QuickSwitcherWindow(DatabaseManager& db, BMessenger target, uint32 openNoteMsg);

	void DispatchMessage(BMessage* message, BHandler* handler) override;
	void MessageReceived(BMessage* msg) override;

private:
	void FilterList(const char* query);
	void OpenSelected();

	DatabaseManager& fDb;
	BMessenger fTarget;
	uint32 fOpenNoteMsg;
	BTextControl* fFilterInput;
	BListView* fResultsList;
	std::vector<NoteSummary> fAllNotes;
	std::vector<int64_t> fVisibleIds;
};

#endif // QUICK_SWITCHER_WINDOW_H
