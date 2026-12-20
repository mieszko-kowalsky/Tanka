#include "TagItem.h"

#include <Font.h>
#include <InterfaceDefs.h>
#include <String.h>
#include <View.h>

static rgb_color GetTagColor(const std::string& name)
{
	static const rgb_color kPalette[] = {
		{ 79, 209, 197, 255 },  // turkusowy
		{ 99, 179, 237, 255 },  // błękitny
		{ 183, 148, 244, 255 }, // fioletowy
		{ 72, 187, 120, 255 },  // zielony
		{ 246, 173, 85, 255 },  // bursztynowy
		{ 246, 135, 179, 255 }  // różowy
	};
	uint32_t h = 2166136261u;
	for (unsigned char c : name) {
		h ^= c;
		h *= 16777619u;
	}
	return kPalette[h % 6];
}

TagItem::TagItem(const std::string& name, int32_t count)
	: BListItem(),
	  fName(name),
	  fCount(count)
{
}

void TagItem::Update(BView* owner, const BFont* font)
{
	BListItem::Update(owner, font);
	font_height fh;
	font->GetHeight(&fh);
	SetHeight(fh.ascent + fh.descent + 10.0f);
}

void TagItem::DrawItem(BView* owner, BRect frame, bool complete)
{
	rgb_color listBg = owner->ViewColor();
	owner->SetHighColor(listBg);
	owner->FillRect(frame);

	BRect pill = frame.InsetByCopy(5.0f, 1.5f);
	bool isDark = (listBg.red < 128);
	rgb_color tagCol = GetTagColor(fName);

	rgb_color pillBg = IsSelected()
		? ui_color(B_LIST_SELECTED_BACKGROUND_COLOR)
		: tint_color(listBg, isDark ? B_LIGHTEN_1_TINT : B_DARKEN_1_TINT);

	rgb_color textCol = IsSelected()
		? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
		: ui_color(B_LIST_ITEM_TEXT_COLOR);

	owner->SetFlags(owner->Flags() | B_SUBPIXEL_PRECISE);
	owner->SetHighColor(pillBg);
	owner->FillRoundRect(pill, 4.0f, 4.0f);

	if (IsSelected()) {
		owner->SetHighColor(tagCol);
		owner->SetPenSize(1.5f);
		owner->StrokeRoundRect(pill, 4.0f, 4.0f);
	}

	// Kolorowy znaczek '#'
	BFont boldFont(be_bold_font);
	font_height fh;
	boldFont.GetHeight(&fh);
	float textY = pill.top + (pill.Height() + fh.ascent - fh.descent) / 2.0f;

	owner->SetFont(&boldFont);
	owner->SetHighColor(tagCol);
	owner->DrawString("#", BPoint(pill.left + 8.0f, textY));

	BFont labelFont(IsSelected() ? be_bold_font : be_plain_font);
	BString label;
	label.SetToFormat("%s (%d)", fName.c_str(), (int)fCount);
	labelFont.TruncateString(&label, B_TRUNCATE_END, pill.Width() - 24.0f);

	owner->SetFont(&labelFont);
	owner->SetHighColor(textCol);
	owner->DrawString(label.String(), BPoint(pill.left + 18.0f, textY));
}
