#include "NotebooksListView.h"
#include "IconMenuItem.h"
#include "NotebookItem.h"
#include "VectorIcons.h"

#include <Catalog.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <Window.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "NotebooksListView"

NotebooksListView::NotebooksListView(const char* name, uint32 renameMsg,
	uint32 exportMdMsg, uint32 exportTkaMsg, uint32 deleteMsg)
	: BListView(name, B_SINGLE_SELECTION_LIST,
		B_WILL_DRAW | B_NAVIGABLE | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
	  fRenameMsg(renameMsg),
	  fExportMdMsg(exportMdMsg),
	  fExportTkaMsg(exportTkaMsg),
	  fDeleteMsg(deleteMsg)
{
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
