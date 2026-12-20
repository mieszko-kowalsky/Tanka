#include "NoteItem.h"
#include "NotebookColors.h"

#include <Catalog.h>
#include <Font.h>
#include <InterfaceDefs.h>
#include <View.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "NoteItem"

static rgb_color BlendColors(rgb_color base, rgb_color accent, float alpha)
{
	rgb_color out;
	out.red = static_cast<uint8>(base.red * (1.0f - alpha) + accent.red * alpha);
	out.green = static_cast<uint8>(base.green * (1.0f - alpha) + accent.green * alpha);
	out.blue = static_cast<uint8>(base.blue * (1.0f - alpha) + accent.blue * alpha);
	out.alpha = 255;
	return out;
}

NoteItem::NoteItem(int64_t id, int64_t notebookId, const std::string& title,
	const std::string& snippet, bool pinned)
	: BListItem(),
	  fId(id),
	  fNotebookId(notebookId),
	  fTitle(title),
	  fSnippet(snippet),
	  fPinned(pinned)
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
	rgb_color nbColor = GetNotebookColor(fNotebookId);

	rgb_color baseCardBg = tint_color(listBg, isDark ? B_LIGHTEN_1_TINT : B_DARKEN_1_TINT);
	rgb_color cardBg = IsSelected()
		? BlendColors(ui_color(B_LIST_SELECTED_BACKGROUND_COLOR), nbColor, 0.28f)
		: BlendColors(baseCardBg, nbColor, isDark ? 0.16f : 0.12f);

	rgb_color titleColor = IsSelected()
		? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
		: ui_color(B_LIST_ITEM_TEXT_COLOR);

	owner->SetFlags(owner->Flags() | B_SUBPIXEL_PRECISE);
	owner->SetHighColor(cardBg);
	owner->FillRoundRect(card, 5.0f, 5.0f);

	// Wyraźny kolorowy pasek notatnika po lewej stronie karty
	BRect stripe(card.left + 2.0f, card.top + 3.0f, card.left + 6.0f, card.bottom - 3.0f);
	owner->SetHighColor(nbColor);
	owner->FillRoundRect(stripe, 2.0f, 2.0f);

	float rightReserve = fPinned ? 24.0f : 10.0f;

	// Jeśli notatka jest przypięta, rysujemy złotą pinezkę po prawej stronie
	if (fPinned) {
		float px = card.right - 13.0f;
		float py = (card.top + card.bottom) * 0.5f;
		owner->SetHighColor(make_color(236, 201, 75));
		owner->FillRoundRect(BRect(px - 3.0f, py - 5.0f, px + 3.0f, py - 2.5f), 1.0f, 1.0f);
		owner->FillRect(BRect(px - 1.5f, py - 2.5f, px + 1.5f, py + 0.5f));
		owner->FillRoundRect(BRect(px - 4.0f, py + 0.5f, px + 4.0f, py + 2.5f), 1.0f, 1.0f);
		owner->SetHighColor(make_color(203, 213, 224));
		owner->StrokeLine(BPoint(px, py + 2.5f), BPoint(px, py + 6.0f));
	}

	BFont titleFont((IsSelected() || fPinned) ? be_bold_font : be_plain_font);
	font_height fh;
	titleFont.GetHeight(&fh);

	BString truncatedTitle(fTitle.empty() ? B_TRANSLATE("(Untitled)") : fTitle.c_str());
	titleFont.TruncateString(&truncatedTitle, B_TRUNCATE_END, card.Width() - 13.0f - rightReserve);

	owner->SetFont(&titleFont);
	owner->SetHighColor(titleColor);
	owner->DrawString(truncatedTitle.String(),
		BPoint(card.left + 13.0f, card.top + (card.Height() + fh.ascent - fh.descent) / 2.0f));
}
