#include "NoteItem.h"

#include <Font.h>
#include <InterfaceDefs.h>
#include <View.h>

NoteItem::NoteItem(int64_t id, const std::string& title, const std::string& snippet)
	: BListItem(),
	  fId(id),
	  fTitle(title),
	  fSnippet(snippet)
{
}

void NoteItem::SetTitle(const std::string& title)
{
	fTitle = title;
}

void NoteItem::SetSnippet(const std::string& snippet)
{
	fSnippet = snippet;
}

void NoteItem::Update(BView* owner, const BFont* font)
{
	BListItem::Update(owner, font);
	font_height fh;
	font->GetHeight(&fh);
	SetHeight(fh.ascent + fh.descent + 14.0f);
}

void NoteItem::DrawItem(BView* owner, BRect frame, bool complete)
{
	rgb_color listBg = owner->ViewColor();
	owner->SetHighColor(listBg);
	owner->FillRect(frame);

	BRect card = frame.InsetByCopy(5.0f, 2.0f);
	bool isDark = (listBg.red < 128);

	rgb_color cardBg = IsSelected()
		? ui_color(B_LIST_SELECTED_BACKGROUND_COLOR)
		: tint_color(listBg, isDark ? B_LIGHTEN_1_TINT : B_DARKEN_1_TINT);

	rgb_color titleColor = IsSelected()
		? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
		: ui_color(B_LIST_ITEM_TEXT_COLOR);

	owner->SetFlags(owner->Flags() | B_SUBPIXEL_PRECISE);
	owner->SetHighColor(cardBg);
	owner->FillRoundRect(card, 5.0f, 5.0f);

	BFont titleFont(IsSelected() ? be_bold_font : be_plain_font);
	font_height fh;
	titleFont.GetHeight(&fh);

	BString truncatedTitle(fTitle.empty() ? "(Bez tytułu)" : fTitle.c_str());
	titleFont.TruncateString(&truncatedTitle, B_TRUNCATE_END, card.Width() - 18.0f);

	owner->SetFont(&titleFont);
	owner->SetHighColor(titleColor);
	owner->DrawString(truncatedTitle.String(),
		BPoint(card.left + 9.0f, card.top + (card.Height() + fh.ascent - fh.descent) / 2.0f));
}
