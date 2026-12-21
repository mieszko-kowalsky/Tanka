#include "QuickSwitcherWindow.h"

#include <Catalog.h>
#include <InterfaceDefs.h>
#include <LayoutBuilder.h>
#include <ListItem.h>
#include <ListView.h>
#include <ScrollView.h>
#include <String.h>
#include <TextControl.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "QuickSwitcherWindow"

enum {
	MSG_QS_FILTER = 'qsfl',
	MSG_QS_INVOKE = 'qsin'
};

QuickSwitcherWindow::QuickSwitcherWindow(DatabaseManager& db, BMessenger target, uint32 openNoteMsg)
	: BWindow(BRect(0, 0, 460, 320), B_TRANSLATE("Quick switcher"),
		B_FLOATING_WINDOW_LOOK, B_MODAL_APP_WINDOW_FEEL,
		B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS),
	  fDb(db),
	  fTarget(target),
	  fOpenNoteMsg(openNoteMsg)
{
	fFilterInput = new BTextControl("qs_input", nullptr, "", new BMessage(MSG_QS_INVOKE));
	fFilterInput->SetModificationMessage(new BMessage(MSG_QS_FILTER));
	fFilterInput->TextView()->SetFlags(fFilterInput->TextView()->Flags() | B_NAVIGABLE);

	fResultsList = new BListView("qs_list", B_SINGLE_SELECTION_LIST);
	fResultsList->SetInvocationMessage(new BMessage(MSG_QS_INVOKE));
	BScrollView* scroll = new BScrollView("qs_scroll", fResultsList, 0, false, true);
	scroll->SetExplicitMinSize(BSize(430, 240));

	BLayoutBuilder::Group<>(this, B_VERTICAL, 8)
		.SetInsets(12, 12, 12, 12)
		.Add(fFilterInput)
		.Add(scroll);

	fAllNotes = fDb.SearchNotes(0, "");
	FilterList("");
	CenterOnScreen();
	fFilterInput->MakeFocus(true);
}

void QuickSwitcherWindow::FilterList(const char* query)
{
	for (int32 i = fResultsList->CountItems() - 1; i >= 0; --i)
		delete fResultsList->RemoveItem(i);
	fVisibleIds.clear();

	BString q(query ? query : "");
	q.Trim();

	for (const auto& note : fAllNotes) {
		BString nbName(fDb.GetNotebookName(note.notebookId).c_str());
		BString title(note.title.empty() ? B_TRANSLATE("(Untitled)") : note.title.c_str());
		if (q.IsEmpty() || title.IFindFirst(q) >= 0 || nbName.IFindFirst(q) >= 0) {
			BString label;
			label.SetToFormat("%s   [%s]", title.String(), nbName.String());
			fResultsList->AddItem(new BStringItem(label.String()));
			fVisibleIds.push_back(note.id);
		}
	}

	if (fResultsList->CountItems() > 0)
		fResultsList->Select(0);
}

void QuickSwitcherWindow::OpenSelected()
{
	int32 idx = fResultsList->CurrentSelection();
	if (idx >= 0 && idx < static_cast<int32>(fVisibleIds.size())) {
		BMessage openMsg(fOpenNoteMsg);
		openMsg.AddInt64("note_id", fVisibleIds[idx]);
		fTarget.SendMessage(&openMsg);
		PostMessage(B_QUIT_REQUESTED);
	}
}

void QuickSwitcherWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	if (message->what == B_KEY_DOWN) {
		int8 key = 0;
		if (message->FindInt8("byte", &key) == B_OK) {
			if (key == B_ESCAPE) {
				PostMessage(B_QUIT_REQUESTED);
				return;
			}
			if (key == B_DOWN_ARROW && fResultsList->CountItems() > 0) {
				int32 cur = fResultsList->CurrentSelection();
				int32 next = (cur + 1 < fResultsList->CountItems()) ? cur + 1 : 0;
				fResultsList->Select(next);
				fResultsList->ScrollToSelection();
				return;
			}
			if (key == B_UP_ARROW && fResultsList->CountItems() > 0) {
				int32 cur = fResultsList->CurrentSelection();
				int32 prev = (cur - 1 >= 0) ? cur - 1 : fResultsList->CountItems() - 1;
				fResultsList->Select(prev);
				fResultsList->ScrollToSelection();
				return;
			}
		}
	}
	BWindow::DispatchMessage(message, handler);
}

void QuickSwitcherWindow::MessageReceived(BMessage* msg)
{
	switch (msg->what) {
		case MSG_QS_FILTER:
			FilterList(fFilterInput->Text());
			break;
		case MSG_QS_INVOKE:
			OpenSelected();
			break;
		default:
			BWindow::MessageReceived(msg);
	}
}
