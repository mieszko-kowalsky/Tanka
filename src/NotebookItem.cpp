#include "NotebookItem.h"
#include "NotebookColors.h"
#include "VectorIcons.h"
#include <Bitmap.h>

#include <Font.h>
#include <InterfaceDefs.h>
#include <View.h>

NotebookItem::NotebookItem(int64_t id, const std::string& name)
	: BListItem(),
	  fId(id),
	  fName(name)
{
}

void NotebookItem::Update(BView* owner, const BFont* font)
{
	BListItem::Update(owner, font);
	font_height fh;
	font->GetHeight(&fh);
	SetHeight(fh.ascent + fh.descent + 12.0f);
}

void NotebookItem::DrawItem(BView* owner, BRect frame, bool complete)
{
	rgb_color listBg = owner->ViewColor();
	owner->SetHighColor(listBg);
	owner->FillRect(frame);

	owner->SetFlags(owner->Flags() | B_SUBPIXEL_PRECISE);

	BRect pill = frame.InsetByCopy(6.0f, 2.0f);
	if (IsSelected()) {
		owner->SetHighColor(ui_color(B_LIST_SELECTED_BACKGROUND_COLOR));
		owner->FillRoundRect(pill, 5.0f, 5.0f);
	}

	float textOffset = 10.0f;

	// Dla konkretnych notatników rysujemy kolorową kropkę po lewej
	if (fId == -1) {
		BBitmap* trashIcon = VectorIcons::Create(VICON_DELETE, 14);
		if (trashIcon != nullptr) {
			owner->SetDrawingMode(B_OP_ALPHA);
			owner->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			float iy = pill.top + (pill.Height() - 14.0f) * 0.5f;
			owner->DrawBitmap(trashIcon, BPoint(pill.left + 6.0f, iy));
			owner->SetDrawingMode(B_OP_COPY);
			delete trashIcon;
		}
		textOffset = 24.0f;
	} else if (fId > 0) {
		float cy = (pill.top + pill.bottom) * 0.5f;
		float cx = pill.left + 11.0f;
		owner->SetHighColor(GetNotebookColor(fId));
		owner->FillEllipse(BPoint(cx, cy), 4.0f, 4.0f);
		textOffset = 21.0f;
	}

	rgb_color textColor = IsSelected()
		? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
		: ui_color(B_LIST_ITEM_TEXT_COLOR);

	BFont font(IsSelected() ? be_bold_font : be_plain_font);
	font_height fh;
	font.GetHeight(&fh);

	BString label(fName.c_str());
	font.TruncateString(&label, B_TRUNCATE_END, pill.Width() - textOffset - 8.0f);

	owner->SetFont(&font);
	owner->SetHighColor(textColor);
	owner->DrawString(label.String(),
		BPoint(pill.left + textOffset, pill.top + (pill.Height() + fh.ascent - fh.descent) / 2.0f));
}
