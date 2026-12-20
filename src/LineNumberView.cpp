#include "LineNumberView.h"

#include <InterfaceDefs.h>
#include <String.h>
#include <TextView.h>

LineNumberView::LineNumberView(BTextView* editor)
	: BView("line_numbers", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	  fEditor(editor),
	  fFont(be_fixed_font)
{
	SetExplicitMinSize(BSize(42, 100));
	SetExplicitMaxSize(BSize(42, B_SIZE_UNLIMITED));
	SetEditorStyle(*be_fixed_font, ui_color(B_DOCUMENT_BACKGROUND_COLOR));
}

void LineNumberView::SetEditorStyle(const BFont& font, rgb_color editorBg)
{
	fFont = font;
	fFont.SetSize(font.Size() * 0.90f);

	int32 luma = (editorBg.red * 299 + editorBg.green * 587 + editorBg.blue * 114) / 1000;
	bool isDark = (luma < 128);

	fBgColor = tint_color(editorBg, isDark ? 0.88f : 1.05f);
	fTextColor = isDark ? make_color(130, 145, 165) : make_color(120, 130, 145);
	fBorderColor = tint_color(editorBg, isDark ? B_LIGHTEN_1_TINT : B_DARKEN_1_TINT);

	SetViewColor(fBgColor);
	Invalidate();
}

void LineNumberView::Draw(BRect updateRect)
{
	if (fEditor == nullptr)
		return;

	BRect bounds = Bounds();
	SetHighColor(fBgColor);
	FillRect(updateRect);

	// Subtelna pionowa linia oddzielająca margines od edytora
	SetHighColor(fBorderColor);
	StrokeLine(BPoint(bounds.right, updateRect.top), BPoint(bounds.right, updateRect.bottom));

	SetFont(&fFont);
	SetHighColor(fTextColor);

	font_height fh;
	fFont.GetHeight(&fh);

	int32 totalLines = fEditor->CountLines();
	if (totalLines <= 0)
		totalLines = 1;

	BPoint scrollOffset = fEditor->Bounds().LeftTop();
	float viewHeight = bounds.Height();

	for (int32 line = 0; line < totalLines; ++line) {
		int32 offset = fEditor->OffsetAt(line);
		BPoint pt = fEditor->PointAt(offset);
		float y = pt.y - scrollOffset.y;

		if (y + fh.ascent + fh.descent < 0)
			continue;
		if (y > viewHeight)
			break;

		BString numStr;
		numStr.SetToFormat("%d", (int)(line + 1));
		float strWidth = fFont.StringWidth(numStr.String());
		DrawString(numStr.String(), BPoint(bounds.right - strWidth - 7.0f, y + fh.ascent));
	}
}
