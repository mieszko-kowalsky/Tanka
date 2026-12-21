#include "NotesListView.h"
#include "IconMenuItem.h"
#include "NoteItem.h"
#include "NotebookColors.h"
#include "VectorIcons.h"

#include <Bitmap.h>
#include <Catalog.h>
#include <Menu.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <View.h>
#include <Window.h>
#include <cstring>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "NotesListView"

static BBitmap* CreateColorDotIcon(rgb_color col)
{
	BRect rect(0, 0, 15, 15);
	BBitmap* bmp = new BBitmap(rect, B_RGBA32, true);
	memset(bmp->Bits(), 0, bmp->BitsLength());
	BView* v = new BView(rect, "dot", B_FOLLOW_ALL, 0);
	bmp->Lock();
	bmp->AddChild(v);
	v->SetFlags(v->Flags() | B_SUBPIXEL_PRECISE);
	v->SetHighColor(col);
	v->FillEllipse(BPoint(7.5f, 7.5f), 5.0f, 5.0f);
	v->Sync();
	bmp->RemoveChild(v);
	delete v;
	bmp->Unlock();
	return bmp;
}

NotesListView::NotesListView(const char* name, DatabaseManager& db,
	uint32 pinMsg, uint32 duplicateMsg, uint32 moveMsg,
	uint32 exportNoteMsg, uint32 exportHtmlMsg, uint32 exportPdfMsg, uint32 deleteMsg, uint32 restoreMsg)
	: BListView(name, B_SINGLE_SELECTION_LIST,
		B_WILL_DRAW | B_NAVIGABLE | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
	  fDb(db),
	  fPinMsg(pinMsg),
	  fDuplicateMsg(duplicateMsg),
	  fMoveMsg(moveMsg),
	  fExportNoteMsg(exportNoteMsg),
	  fExportHtmlMsg(exportHtmlMsg),
	  fExportPdfMsg(exportPdfMsg),
	  fDeleteMsg(deleteMsg),
	  fRestoreMsg(restoreMsg),
	  fInTrash(false)
{
}

void NotesListView::MouseDown(BPoint where)
{
	MakeFocus(true);
	uint32 buttons = 0;
	BPoint currentPos;
	GetMouse(&currentPos, &buttons, false);

	if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		int32 index = IndexOf(where);
		if (index >= 0) {
			auto* item = dynamic_cast<NoteItem*>(ItemAt(index));
			if (item != nullptr) {
				if (fInTrash) {
					BPopUpMenu* tMenu = new BPopUpMenu("trash_note_ctx", false, false);
					BMessage* rMsg = new BMessage(fRestoreMsg); rMsg->AddInt64("note_id", item->Id());
					tMenu->AddItem(new IconMenuItem(B_TRANSLATE("Restore note"),
						rMsg, VectorIcons::Create(VICON_UNDO, 16)));
					tMenu->AddSeparatorItem();
					BMessage* dpMsg = new BMessage(fDeleteMsg); dpMsg->AddInt64("note_id", item->Id());
					tMenu->AddItem(new IconMenuItem(B_TRANSLATE("Delete permanently"),
						dpMsg, VectorIcons::Create(VICON_DELETE, 16)));
					tMenu->SetTargetForItems(Window());
					ConvertToScreen(&where);
					tMenu->Go(where, true, true, true);
					return;
				}
				BPopUpMenu* menu = new BPopUpMenu("note_context", false, false);

				const char* pinLabel = item->IsPinned()
					? B_TRANSLATE("Unpin note")
					: B_TRANSLATE("Pin to top");
				menu->AddItem(new IconMenuItem(pinLabel,
					new BMessage(fPinMsg), VectorIcons::Create(VICON_PIN, 16)));

				menu->AddItem(new IconMenuItem(B_TRANSLATE("Duplicate note"),
					new BMessage(fDuplicateMsg), VectorIcons::Create(VICON_DUPLICATE, 16)));

				// Podmenu przenoszenia do innego notatnika
				BMenu* moveMenu = new BMenu(B_TRANSLATE("Move to notebook"));
				auto notebooks = fDb.GetNotebooks();
				for (const auto& nb : notebooks) {
					BMessage* mvMsg = new BMessage(fMoveMsg);
					mvMsg->AddInt64("target_nb_id", nb.id);
					BMenuItem* nbItem = new IconMenuItem(nb.name.c_str(), mvMsg,
						CreateColorDotIcon(GetNotebookColor(nb.id)));
					if (nb.id == item->NotebookId())
						nbItem->SetEnabled(false);
					moveMenu->AddItem(nbItem);
				}
				moveMenu->SetTargetForItems(Window());
				menu->AddItem(new IconMenuItem(moveMenu, VectorIcons::Create(VICON_NEW_NOTEBOOK, 16)));

				menu->AddSeparatorItem();

				BMessage* exMdMsg = new BMessage(fExportNoteMsg);
				exMdMsg->AddInt64("note_id", item->Id());
				menu->AddItem(new IconMenuItem(B_TRANSLATE("Export note to .md…"),
					exMdMsg, VectorIcons::Create(VICON_EXPORT, 16)));

				BMessage* exHtmlMsg = new BMessage(fExportHtmlMsg);
				exHtmlMsg->AddInt64("note_id", item->Id());
				menu->AddItem(new IconMenuItem(B_TRANSLATE("Export note to HTML…"),
					exHtmlMsg, VectorIcons::Create(VICON_EXPORT, 16)));

				BMessage* exPdfMsg = new BMessage(fExportPdfMsg);
				exPdfMsg->AddInt64("note_id", item->Id());
				menu->AddItem(new IconMenuItem(B_TRANSLATE("Export note to PDF…"),
					exPdfMsg, VectorIcons::Create(VICON_EXPORT, 16)));

				menu->AddSeparatorItem();

				BMessage* dMsg = new BMessage(fDeleteMsg); dMsg->AddInt64("note_id", item->Id());
				menu->AddItem(new IconMenuItem(B_TRANSLATE("Delete note"),
					dMsg, VectorIcons::Create(VICON_DELETE, 16)));

				menu->SetTargetForItems(Window());
				ConvertToScreen(&where);
				menu->Go(where, true, true, true);
			}
		}
		return;
	}

	BListView::MouseDown(where);
}

bool NotesListView::InitiateDrag(BPoint point, int32 index, bool wasSelected)
{
	auto* item = dynamic_cast<NoteItem*>(ItemAt(index));
	if (item == nullptr)
		return false;

	BMessage dragMsg('tknd');
	dragMsg.AddInt64("note_id", item->Id());
	dragMsg.AddInt64("from_nb_id", item->NotebookId());

	BRect frame = ItemFrame(index);
	BRect bmpRect(0, 0, frame.Width(), frame.Height());
	BBitmap* dragBmp = new BBitmap(bmpRect, B_RGBA32, true);
	memset(dragBmp->Bits(), 0, dragBmp->BitsLength());

	BView* v = new BView(bmpRect, "drag_card", B_FOLLOW_ALL, 0);
	dragBmp->Lock();
	dragBmp->AddChild(v);
	v->SetViewColor(ui_color(B_LIST_BACKGROUND_COLOR));
	item->DrawItem(v, bmpRect, true);
	v->SetHighColor(GetNotebookColor(item->NotebookId()));
	v->SetPenSize(2.0f);
	v->StrokeRoundRect(bmpRect.InsetByCopy(5.0f, 2.0f), 5.0f, 5.0f);
	v->Sync();
	dragBmp->RemoveChild(v);
	delete v;
	dragBmp->Unlock();

	BPoint offset(point.x - frame.left, point.y - frame.top);
	DragMessage(&dragMsg, dragBmp, B_OP_ALPHA, offset);
	return true;
}

void NotesListView::KeyDown(const char* bytes, int32 numBytes)
{
	if (numBytes == 1 && bytes[0] == B_DELETE) {
		int32 idx = CurrentSelection();
		if (idx >= 0 && Window() != nullptr) {
			auto* item = dynamic_cast<NoteItem*>(ItemAt(idx));
			if (item != nullptr) {
				BMessage delMsg(fDeleteMsg);
				delMsg.AddInt64("note_id", item->Id());
				Window()->PostMessage(&delMsg);
				return;
			}
		}
	}
	BListView::KeyDown(bytes, numBytes);
}
