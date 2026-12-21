#include "NotebooksListView.h"
#include "IconMenuItem.h"
#include "NotebookColors.h"
#include "NotebookItem.h"
#include "VectorIcons.h"

#include <Catalog.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <Window.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "NotebooksListView"

NotebooksListView::NotebooksListView(const char* name, uint32 renameMsg,
	uint32 exportMdMsg, uint32 exportTkaMsg, uint32 deleteMsg, uint32 dropNoteMsg, uint32 emptyTrashMsg)
	: BListView(name, B_SINGLE_SELECTION_LIST,
		B_WILL_DRAW | B_NAVIGABLE | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
	  fRenameMsg(renameMsg),
	  fExportMdMsg(exportMdMsg),
	  fExportTkaMsg(exportTkaMsg),
	  fDeleteMsg(deleteMsg),
	  fDropNoteMsg(dropNoteMsg),
	  fEmptyTrashMsg(emptyTrashMsg),
	  fDropHoverIndex(-1)
{
}

void NotebooksListView::MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage)
{
	int32 newHover = -1;
	if (dragMessage != nullptr && dragMessage->what == 'tknd'
		&& (transit == B_INSIDE_VIEW || transit == B_ENTERED_VIEW)) {
		int32 idx = IndexOf(where);
		if (idx >= 0) {
			auto* nbItem = dynamic_cast<NotebookItem*>(ItemAt(idx));
			if (nbItem != nullptr && nbItem->Id() > 0)
				newHover = idx;
		}
	}

	if (newHover != fDropHoverIndex) {
		int32 oldHover = fDropHoverIndex;
		fDropHoverIndex = newHover;
		if (oldHover >= 0)
			InvalidateItem(oldHover);
		if (fDropHoverIndex >= 0)
			InvalidateItem(fDropHoverIndex);
	}

	BListView::MouseMoved(where, transit, dragMessage);
}

void NotebooksListView::Draw(BRect updateRect)
{
	BListView::Draw(updateRect);

	if (fDropHoverIndex >= 0) {
		auto* nbItem = dynamic_cast<NotebookItem*>(ItemAt(fDropHoverIndex));
		if (nbItem != nullptr) {
			BRect pill = ItemFrame(fDropHoverIndex).InsetByCopy(5.0f, 2.0f);
			SetFlags(Flags() | B_SUBPIXEL_PRECISE);
			SetHighColor(GetNotebookColor(nbItem->Id()));
			SetPenSize(2.0f);
			StrokeRoundRect(pill, 5.0f, 5.0f);
		}
	}
}

void NotebooksListView::MouseDown(BPoint where)
{
	uint32 buttons = 0;
	BPoint currentPos;
	GetMouse(&currentPos, &buttons, false);

	if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		int32 index = IndexOf(where);
		if (index >= 0) {
			Select(index);
			auto* item = dynamic_cast<NotebookItem*>(ItemAt(index));
			if (item != nullptr) {
				if (item->Id() == -1) {
					BPopUpMenu* trashMenu = new BPopUpMenu("trash_context", false, false);
					trashMenu->AddItem(new IconMenuItem(B_TRANSLATE("Empty trash…"),
						new BMessage(fEmptyTrashMsg), VectorIcons::Create(VICON_DELETE, 16)));
					trashMenu->SetTargetForItems(Window());
					ConvertToScreen(&where);
					trashMenu->Go(where, true, true, true);
					return;
				}
				bool isEditable = (item->Id() > 0);

				BPopUpMenu* menu = new BPopUpMenu("nb_context", false, false);

				BMenuItem* renameItem = new IconMenuItem(B_TRANSLATE("Rename…"),
					new BMessage(fRenameMsg), VectorIcons::Create(VICON_NEW_NOTEBOOK, 16));
				renameItem->SetEnabled(isEditable);
				menu->AddItem(renameItem);

				menu->AddSeparatorItem();

				menu->AddItem(new IconMenuItem(B_TRANSLATE("Export to .md…"),
					new BMessage(fExportMdMsg), VectorIcons::Create(VICON_EXPORT, 16)));
				menu->AddItem(new IconMenuItem(B_TRANSLATE("Export to .tka…"),
					new BMessage(fExportTkaMsg), VectorIcons::Create(VICON_EXPORT, 16)));

				menu->AddSeparatorItem();

				BMenuItem* deleteItem = new IconMenuItem(B_TRANSLATE("Delete notebook"),
					new BMessage(fDeleteMsg), VectorIcons::Create(VICON_DELETE, 16));
				deleteItem->SetEnabled(isEditable);
				menu->AddItem(deleteItem);

				menu->SetTargetForItems(Window());
				ConvertToScreen(&where);
				menu->Go(where, true, true, true);
			}
		}
		return;
	}

	BListView::MouseDown(where);
}

void NotebooksListView::MessageReceived(BMessage* msg)
{
	if (msg->what == 'tknd') {
		if (fDropHoverIndex >= 0) {
			int32 old = fDropHoverIndex;
			fDropHoverIndex = -1;
			InvalidateItem(old);
		}

		int64_t noteId = -1;
		BPoint dropPt;
		if (msg->FindInt64("note_id", &noteId) == B_OK && msg->FindPoint("_drop_point_", &dropPt) == B_OK) {
			ConvertFromScreen(&dropPt);
			int32 idx = IndexOf(dropPt);
			if (idx >= 0) {
				auto* nbItem = dynamic_cast<NotebookItem*>(ItemAt(idx));
				if (nbItem != nullptr && nbItem->Id() > 0) {
					BMessage moveMsg(fDropNoteMsg);
					moveMsg.AddInt64("note_id", noteId);
					moveMsg.AddInt64("target_nb_id", nbItem->Id());
					BMessenger(Window()).SendMessage(&moveMsg);
				}
			}
		}
		return;
	}
	BListView::MessageReceived(msg);
}
