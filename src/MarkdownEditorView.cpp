#include "MarkdownEditorView.h"

#include <Font.h>
#include <InterfaceDefs.h>
#include <cstring>

MarkdownEditorView::MarkdownEditorView(const char* name, BHandler* target, uint32 changeMsg)
	: BTextView(name),
	  fTarget(target),
	  fChangeMsg(changeMsg),
	  fSuppressNotify(false)
{
	SetStylable(true);
	SetWordWrap(true);
}

void MarkdownEditorView::SetPlainTextAndHighlight(const char* text)
{
	fSuppressNotify = true;
	SetText(text ? text : "");
	HighlightSyntax();
	fSuppressNotify = false;
}

void MarkdownEditorView::InsertText(const char* text, int32 length, int32 offset,
	const text_run_array* runs)
{
	BTextView::InsertText(text, length, offset, runs);
	if (!fSuppressNotify) {
		HighlightSyntax();
		if (fTarget != nullptr)
			BMessenger(fTarget).SendMessage(fChangeMsg);
	}
}

void MarkdownEditorView::DeleteText(int32 fromOffset, int32 toOffset)
{
	BTextView::DeleteText(fromOffset, toOffset);
	if (!fSuppressNotify) {
		HighlightSyntax();
		if (fTarget != nullptr)
			BMessenger(fTarget).SendMessage(fChangeMsg);
	}
}

void MarkdownEditorView::HighlightSyntax()
{
	int32 totalLen = TextLength();
	if (totalLen <= 0)
		return;

	const char* buf = Text();
	rgb_color baseFg = ui_color(B_DOCUMENT_TEXT_COLOR);
	bool isDark = (ui_color(B_DOCUMENT_BACKGROUND_COLOR).red < 128);

	rgb_color headerCol = isDark ? make_color(99, 179, 237) : make_color(25, 100, 180);
	rgb_color boldCol = isDark ? make_color(246, 224, 94) : make_color(170, 110, 0);
	rgb_color italicCol = isDark ? make_color(129, 230, 217) : make_color(20, 130, 120);
	rgb_color codeCol = isDark ? make_color(104, 211, 145) : make_color(30, 135, 70);
	rgb_color quoteCol = isDark ? make_color(183, 148, 244) : make_color(110, 65, 180);

	BFont baseFont(be_fixed_font);
	baseFont.SetSize(be_plain_font->Size() * 1.03f);

	BFont boldFont(baseFont);
	boldFont.SetFace(B_BOLD_FACE);

	BFont italicFont(baseFont);
	italicFont.SetFace(B_ITALIC_FACE);

	SetFontAndColor(0, totalLen, &baseFont, B_FONT_ALL, &baseFg);

	int32 pos = 0;
	bool inCodeBlock = false;

	while (pos < totalLen) {
		int32 lineEnd = pos;
		while (lineEnd < totalLen && buf[lineEnd] != '\n')
			++lineEnd;

		int32 lineLen = lineEnd - pos;
		if (lineLen >= 3 && strncmp(buf + pos, "```", 3) == 0) {
			inCodeBlock = !inCodeBlock;
			SetFontAndColor(pos, lineEnd, &boldFont, B_FONT_ALL, &codeCol);
		} else if (inCodeBlock) {
			SetFontAndColor(pos, lineEnd, &baseFont, B_FONT_ALL, &codeCol);
		} else if (lineLen >= 2 && buf[pos] == '#') {
			SetFontAndColor(pos, lineEnd, &boldFont, B_FONT_ALL, &headerCol);
		} else if (lineLen >= 2 && buf[pos] == '>' && buf[pos + 1] == ' ') {
			SetFontAndColor(pos, lineEnd, &italicFont, B_FONT_ALL, &quoteCol);
		} else {
			if (lineLen >= 2 && (buf[pos] == '-' || buf[pos] == '*') && buf[pos + 1] == ' ')
				SetFontAndColor(pos, pos + 2, &boldFont, B_FONT_ALL, &quoteCol);

			for (int32 i = pos; i < lineEnd; ++i) {
				if (i + 1 < lineEnd && buf[i] == '*' && buf[i + 1] == '*') {
					int32 end = i + 2;
					while (end + 1 < lineEnd && !(buf[end] == '*' && buf[end + 1] == '*'))
						++end;
					if (end + 1 < lineEnd) {
						SetFontAndColor(i, end + 2, &boldFont, B_FONT_ALL, &boldCol);
						i = end + 1;
						continue;
					}
				}
				if (buf[i] == '`') {
					int32 end = i + 1;
					while (end < lineEnd && buf[end] != '`')
						++end;
					if (end < lineEnd) {
						SetFontAndColor(i, end + 1, &baseFont, B_FONT_ALL, &codeCol);
						i = end;
						continue;
					}
				}
				if (buf[i] == '*') {
					int32 end = i + 1;
					while (end < lineEnd && buf[end] != '*')
						++end;
					if (end < lineEnd && end > i + 1) {
						SetFontAndColor(i, end + 1, &italicFont, B_FONT_ALL, &italicCol);
						i = end;
						continue;
					}
				}
			}
		}

		pos = lineEnd + 1;
	}
}
