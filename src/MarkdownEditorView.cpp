#include "MarkdownEditorView.h"

#include <InterfaceDefs.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <Entry.h>
#include <NodeInfo.h>
#include <Path.h>
#include <String.h>
#include <Window.h>

MarkdownEditorView::MarkdownEditorView(const char* name, BHandler* target, uint32 changeMsg)
	: BTextView(name),
	  fTarget(target),
	  fGutter(nullptr),
	  fChangeMsg(changeMsg),
	  fSuppressNotify(false),
	  fBaseFont(be_fixed_font),
	  fBgColor(ui_color(B_DOCUMENT_BACKGROUND_COLOR)),
	  fHistoryIndex(-1),
	  fSearchStart(-1),
	  fSearchEnd(-1)
{
	SetStylable(true);
	SetWordWrap(true);
}

void MarkdownEditorView::ScrollTo(BPoint where)
{
	BTextView::ScrollTo(where);
	if (fGutter != nullptr && !fGutter->IsHidden())
		fGutter->Invalidate();
}

void MarkdownEditorView::SetEditorStyle(const BFont& font, rgb_color bgColor)
{
	fBaseFont = font;
	fBgColor = bgColor;
	SetViewColor(bgColor);
	HighlightSyntax();
	Invalidate();
}

void MarkdownEditorView::SetPlainTextAndHighlight(const char* text)
{
	fSuppressNotify = true;
	SetText(text ? text : "");
	HighlightSyntax();
	fHistory.clear();
	fHistoryIndex = -1;
	RecordSnapshot();
	fSuppressNotify = false;
}

void MarkdownEditorView::RecordSnapshot()
{
	int32 s = 0, e = 0;
	GetSelection(&s, &e);
	EditorSnapshot snap{ Text() ? Text() : "", s, e };

	if (fHistoryIndex >= 0 && fHistoryIndex < static_cast<int32>(fHistory.size())) {
		if (fHistory[fHistoryIndex].text == snap.text)
			return;
		fHistory.erase(fHistory.begin() + fHistoryIndex + 1, fHistory.end());
	}

	if (fHistory.size() >= 100) {
		fHistory.erase(fHistory.begin());
		if (fHistoryIndex > 0)
			--fHistoryIndex;
	}

	fHistory.push_back(snap);
	fHistoryIndex = static_cast<int32>(fHistory.size()) - 1;
}

void MarkdownEditorView::ApplySnapshot(const EditorSnapshot& snap)
{
	fSuppressNotify = true;
	SetText(snap.text.c_str());
	HighlightSyntax();
	Select(snap.selStart, snap.selEnd);
	fSuppressNotify = false;

	if (fTarget != nullptr)
		BMessenger(fTarget).SendMessage(fChangeMsg);
}

void MarkdownEditorView::ReplaceRangeWithUndo(int32 start, int32 end, const char* replacement)
{
	fSuppressNotify = true;
	BTextView::DeleteText(start, end);
	int32 len = replacement ? static_cast<int32>(strlen(replacement)) : 0;
	if (len > 0)
		BTextView::InsertText(replacement, len, start, nullptr);
	Select(start, start + len);
	fSuppressNotify = false;

	HighlightSyntax();
	RecordSnapshot();
	if (fTarget != nullptr)
		BMessenger(fTarget).SendMessage(fChangeMsg);
}

void MarkdownEditorView::ReplaceAllWithUndo(const char* newText)
{
	fSuppressNotify = true;
	SetText(newText ? newText : "");
	fSuppressNotify = false;

	HighlightSyntax();
	RecordSnapshot();
	if (fTarget != nullptr)
		BMessenger(fTarget).SendMessage(fChangeMsg);
}

void MarkdownEditorView::PerformUndo()
{
	if (CanUndoAction()) {
		--fHistoryIndex;
		ApplySnapshot(fHistory[fHistoryIndex]);
	}
}

void MarkdownEditorView::PerformRedo()
{
	if (CanRedoAction()) {
		++fHistoryIndex;
		ApplySnapshot(fHistory[fHistoryIndex]);
	}
}

void MarkdownEditorView::InsertText(const char* text, int32 length, int32 offset,
	const text_run_array* runs)
{
	BTextView::InsertText(text, length, offset, runs);
	if (fSuppressNotify)
		return;

	if (length == 1 && text != nullptr) {
		char ch = text[0];
		int32 afterPos = offset + 1;
		const char* buf = Text();
		int32 total = TextLength();

		fSuppressNotify = true;

		// 1. Trzy odwrócone apostrofy ``` -> automatyczne zamknięcie bloku kodu
		if (ch == '`' && afterPos >= 3
			&& buf[afterPos - 2] == '`' && buf[afterPos - 3] == '`') {
			// Jeśli wcześniej domknęliśmy pojedyncze `, zamieniamy je na pełny blok
			if (afterPos < total && buf[afterPos] == '`')
				BTextView::DeleteText(afterPos, afterPos + 1);
			const char* closingBlock = "\n\n```";
			BTextView::InsertText(closingBlock, 5, afterPos, nullptr);
			Select(afterPos + 1, afterPos + 1);
		}
		// 2. Pojedynczy znak kodu ` -> domknięcie `
		else if (ch == '`' && (afterPos == 1 || buf[afterPos - 2] != '`')) {
			BTextView::InsertText("`", 1, afterPos, nullptr);
			Select(afterPos, afterPos);
		}
		// 3. Nawiasy [ (w tym [[ -> [[]]) oraz (
		else if (ch == '[') {
			if (afterPos >= 2 && buf[afterPos - 2] == '[' && afterPos < total && buf[afterPos] == ']') {
				BTextView::InsertText("]", 1, afterPos, nullptr);
				Select(afterPos, afterPos);
			} else {
				BTextView::InsertText("]", 1, afterPos, nullptr);
				Select(afterPos, afterPos);
			}
		} else if (ch == '(') {
			BTextView::InsertText(")", 1, afterPos, nullptr);
			Select(afterPos, afterPos);
		}
		// 4. Gwiazdka * (kursywa *...* oraz pogrubienie **...**)
		else if (ch == '*') {
			if (afterPos >= 2 && buf[afterPos - 2] == '*' && afterPos < total && buf[afterPos] == '*') {
				BTextView::InsertText("*", 1, afterPos, nullptr);
				Select(afterPos, afterPos);
			} else if (afterPos == 1 || buf[afterPos - 2] != '*') {
				BTextView::InsertText("*", 1, afterPos, nullptr);
				Select(afterPos, afterPos);
			}
		}
		// 5. Podwójne ~~ (przekreślenie) oraz == (wyróżnienie)
		else if (ch == '~' && afterPos >= 2 && buf[afterPos - 2] == '~') {
			BTextView::InsertText("~~", 2, afterPos, nullptr);
			Select(afterPos, afterPos);
		} else if (ch == '=' && afterPos >= 2 && buf[afterPos - 2] == '=') {
			BTextView::InsertText("==", 2, afterPos, nullptr);
			Select(afterPos, afterPos);
		}
		// 6. Inteligentny Enter dla list i cytatów
		else if (ch == '\n' && offset > 0) {
			int32 prevLineStart = offset - 1;
			while (prevLineStart > 0 && buf[prevLineStart - 1] != '\n')
				--prevLineStart;
			std::string prevLine(buf + prevLineStart, offset - prevLineStart);

			// Przycinamy końcowe spacje do sprawdzenia, czy linia zawiera tylko pusty znacznik
			std::string trimmed = prevLine;
			while (!trimmed.empty() && (trimmed.back() == ' ' || trimmed.back() == '\t'))
				trimmed.pop_back();

			bool isEmptyMarker = (trimmed == "-" || trimmed == "*" || trimmed == ">"
				|| trimmed == "- [ ]" || trimmed == "- [x]" || trimmed == "- [X]");
			if (!isEmptyMarker && trimmed.size() >= 2 && trimmed.back() == '.') {
				bool allDigits = true;
				for (size_t k = 0; k + 1 < trimmed.size(); ++k) {
					if (trimmed[k] < '0' || trimmed[k] > '9') { allDigits = false; break; }
				}
				if (allDigits) isEmptyMarker = true;
			}

			if (isEmptyMarker) {
				// Usuwamy pusty znacznik i zostawiamy czystą linię
				BTextView::DeleteText(prevLineStart, offset);
				Select(prevLineStart + 1, prevLineStart + 1);
			} else if (prevLine.rfind("- [ ] ", 0) == 0 || prevLine.rfind("- [x] ", 0) == 0 || prevLine.rfind("- [X] ", 0) == 0) {
				BTextView::InsertText("- [ ] ", 6, afterPos, nullptr);
			} else if (prevLine.rfind("- ", 0) == 0) {
				BTextView::InsertText("- ", 2, afterPos, nullptr);
			} else if (prevLine.rfind("* ", 0) == 0) {
				BTextView::InsertText("* ", 2, afterPos, nullptr);
			} else if (prevLine.rfind("> ", 0) == 0) {
				BTextView::InsertText("> ", 2, afterPos, nullptr);
			} else if (prevLine.size() >= 3 && prevLine[0] >= '0' && prevLine[0] <= '9') {
				size_t dEnd = 1;
				while (dEnd < prevLine.size() && prevLine[dEnd] >= '0' && prevLine[dEnd] <= '9') ++dEnd;
				if (dEnd + 1 < prevLine.size() && prevLine[dEnd] == '.' && prevLine[dEnd + 1] == ' ') {
					int nextNum = atoi(prevLine.substr(0, dEnd).c_str()) + 1;
					char numBuf[24];
					int nLen = snprintf(numBuf, sizeof(numBuf), "%d. ", nextNum);
					BTextView::InsertText(numBuf, nLen, afterPos, nullptr);
				}
			}
		}

		fSuppressNotify = false;
	}

	HighlightSyntax();
	RecordSnapshot();
	if (fTarget != nullptr)
		BMessenger(fTarget).SendMessage(fChangeMsg);
}

void MarkdownEditorView::DeleteText(int32 fromOffset, int32 toOffset)
{
	BTextView::DeleteText(fromOffset, toOffset);
	if (!fSuppressNotify) {
		HighlightSyntax();
		RecordSnapshot();
		if (fTarget != nullptr)
			BMessenger(fTarget).SendMessage(fChangeMsg);
	}
}

void MarkdownEditorView::SetSearchHighlight(int32 start, int32 end)
{
	fSearchStart = start;
	fSearchEnd = end;
	HighlightSyntax();
}

void MarkdownEditorView::HighlightSyntax()
{
	int32 totalLen = TextLength();
	int32 luma = (fBgColor.red * 299 + fBgColor.green * 587 + fBgColor.blue * 114) / 1000;
	bool isDark = (luma < 128);

	rgb_color baseFg = isDark ? make_color(235, 240, 245) : make_color(30, 35, 42);
	rgb_color headerCol = isDark ? make_color(99, 179, 237) : make_color(25, 100, 180);
	rgb_color boldCol = isDark ? make_color(246, 224, 94) : make_color(170, 110, 0);
	rgb_color italicCol = isDark ? make_color(129, 230, 217) : make_color(20, 130, 120);
	rgb_color codeCol = isDark ? make_color(104, 211, 145) : make_color(30, 135, 70);
	rgb_color quoteCol = isDark ? make_color(183, 148, 244) : make_color(110, 65, 180);
	rgb_color strikeCol = isDark ? make_color(252, 129, 129) : make_color(190, 45, 45);
	rgb_color linkCol = isDark ? make_color(79, 209, 197) : make_color(15, 115, 150);
	rgb_color hrCol = isDark ? make_color(113, 128, 150) : make_color(150, 160, 175);

	BFont boldFont(fBaseFont);
	boldFont.SetFace(B_BOLD_FACE);

	BFont italicFont(fBaseFont);
	italicFont.SetFace(B_ITALIC_FACE);

	BFont strikeFont(fBaseFont);
	strikeFont.SetFace(B_STRIKEOUT_FACE);

	BFont linkFont(fBaseFont);
	linkFont.SetFace(B_UNDERSCORE_FACE);

	SetFontAndColor(0, totalLen, &fBaseFont, B_FONT_ALL, &baseFg);
	if (fGutter != nullptr && !fGutter->IsHidden())
		fGutter->Invalidate();
	if (totalLen <= 0)
		return;

	const char* buf = Text();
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
			SetFontAndColor(pos, lineEnd, &fBaseFont, B_FONT_ALL, &codeCol);
		} else if (lineLen >= 2 && buf[pos] == '|') {
			bool isSep = (strstr(std::string(buf + pos, lineLen).c_str(), "---") != nullptr);
			SetFontAndColor(pos, lineEnd, isSep ? &boldFont : &fBaseFont, B_FONT_ALL, &linkCol);
		} else if (lineLen == 3 && (strncmp(buf + pos, "---", 3) == 0 || strncmp(buf + pos, "***", 3) == 0)) {
			SetFontAndColor(pos, lineEnd, &boldFont, B_FONT_ALL, &hrCol);
		} else if (lineLen >= 2 && buf[pos] == '#') {
			SetFontAndColor(pos, lineEnd, &boldFont, B_FONT_ALL, &headerCol);
		} else if (lineLen >= 2 && buf[pos] == '>' && buf[pos + 1] == ' ') {
			SetFontAndColor(pos, lineEnd, &italicFont, B_FONT_ALL, &quoteCol);
		} else {
			if (lineLen >= 6 && (strncmp(buf + pos, "- [ ] ", 6) == 0
				|| strncmp(buf + pos, "- [x] ", 6) == 0 || strncmp(buf + pos, "- [X] ", 6) == 0)) {
				SetFontAndColor(pos, pos + 6, &boldFont, B_FONT_ALL, &codeCol);
			} else if (lineLen >= 2 && (buf[pos] == '-' || buf[pos] == '*') && buf[pos + 1] == ' ') {
				SetFontAndColor(pos, pos + 2, &boldFont, B_FONT_ALL, &quoteCol);
			} else if (lineLen >= 3 && buf[pos] >= '0' && buf[pos] <= '9') {
				int32 dEnd = pos + 1;
				while (dEnd < lineEnd && buf[dEnd] >= '0' && buf[dEnd] <= '9') ++dEnd;
				if (dEnd + 1 < lineEnd && buf[dEnd] == '.' && buf[dEnd + 1] == ' ')
					SetFontAndColor(pos, dEnd + 2, &boldFont, B_FONT_ALL, &quoteCol);
			}

			for (int32 i = pos; i < lineEnd; ++i) {
				if (i + 1 < lineEnd && buf[i] == '!' && buf[i + 1] == '[') {
					int32 closeB = i + 2;
					while (closeB < lineEnd && buf[closeB] != ']') ++closeB;
					if (closeB + 2 < lineEnd && buf[closeB + 1] == '(') {
						int32 closeP = closeB + 2;
						while (closeP < lineEnd && buf[closeP] != ')') ++closeP;
						if (closeP < lineEnd) {
							SetFontAndColor(i, closeP + 1, &boldFont, B_FONT_ALL, &codeCol);
							i = closeP;
							continue;
						}
					}
				}
				if (i + 1 < lineEnd && buf[i] == '=' && buf[i + 1] == '=') {
					int32 end = i + 2;
					while (end + 1 < lineEnd && !(buf[end] == '=' && buf[end + 1] == '=')) ++end;
					if (end + 1 < lineEnd) {
						SetFontAndColor(i, end + 2, &boldFont, B_FONT_ALL, &boldCol);
						i = end + 1;
						continue;
					}
				}
				if (i + 1 < lineEnd && buf[i] == '*' && buf[i + 1] == '*') {
					int32 end = i + 2;
					while (end + 1 < lineEnd && !(buf[end] == '*' && buf[end + 1] == '*')) ++end;
					if (end + 1 < lineEnd) {
						SetFontAndColor(i, end + 2, &boldFont, B_FONT_ALL, &boldCol);
						i = end + 1;
						continue;
					}
				}
				if (i + 1 < lineEnd && buf[i] == '~' && buf[i + 1] == '~') {
					int32 end = i + 2;
					while (end + 1 < lineEnd && !(buf[end] == '~' && buf[end + 1] == '~')) ++end;
					if (end + 1 < lineEnd) {
						SetFontAndColor(i, end + 2, &strikeFont, B_FONT_ALL, &strikeCol);
						i = end + 1;
						continue;
					}
				}
				// Tagi #nazwa w linii
				if (buf[i] == '#' && (i == pos || buf[i - 1] == ' ' || buf[i - 1] == '\t')
					&& i + 1 < lineEnd && buf[i + 1] != '#' && buf[i + 1] != ' ') {
					int32 tEnd = i + 1;
					while (tEnd < lineEnd && buf[tEnd] != ' ' && buf[tEnd] != '\t'
						&& buf[tEnd] != ',' && buf[tEnd] != '.') {
						++tEnd;
					}
					SetFontAndColor(i, tEnd, &boldFont, B_FONT_ALL, &quoteCol);
					i = tEnd - 1;
					continue;
				}
				// Linki wiki [[Tytuł notatki]]
				if (i + 1 < lineEnd && buf[i] == '[' && buf[i + 1] == '[') {
					int32 end = i + 2;
					while (end + 1 < lineEnd && !(buf[end] == ']' && buf[end + 1] == ']')) ++end;
					if (end + 1 < lineEnd) {
						SetFontAndColor(i, end + 2, &boldFont, B_FONT_ALL, &linkCol);
						i = end + 1;
						continue;
					}
				}
				if (buf[i] == '[') {
					int32 closeBracket = i + 1;
					while (closeBracket < lineEnd && buf[closeBracket] != ']') ++closeBracket;
					if (closeBracket + 2 < lineEnd && buf[closeBracket + 1] == '(') {
						int32 closeParen = closeBracket + 2;
						while (closeParen < lineEnd && buf[closeParen] != ')') ++closeParen;
						if (closeParen < lineEnd) {
							SetFontAndColor(i, closeParen + 1, &linkFont, B_FONT_ALL, &linkCol);
							i = closeParen;
							continue;
						}
					}
				}
				if (buf[i] == '`') {
					int32 end = i + 1;
					while (end < lineEnd && buf[end] != '`') ++end;
					if (end < lineEnd) {
						SetFontAndColor(i, end + 1, &fBaseFont, B_FONT_ALL, &codeCol);
						i = end;
						continue;
					}
				}
				if (buf[i] == '*') {
					int32 end = i + 1;
					while (end < lineEnd && buf[end] != '*') ++end;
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

	if (fSearchStart >= 0 && fSearchEnd > fSearchStart && fSearchEnd <= totalLen) {
		rgb_color matchCol = isDark ? make_color(255, 130, 90) : make_color(210, 40, 40);
		BFont matchFont(boldFont);
		matchFont.SetFace(B_BOLD_FACE | B_UNDERSCORE_FACE);
		SetFontAndColor(fSearchStart, fSearchEnd, &matchFont, B_FONT_ALL, &matchCol);
	}
}

void MarkdownEditorView::MessageReceived(BMessage* msg)
{
	if (msg->what == B_SIMPLE_DATA) {
		entry_ref ref;
		if (msg->FindRef("refs", &ref) == B_OK) {
			BString fileName(ref.name);
			if (fileName.IEndsWith(".md") || fileName.IEndsWith(".markdown")
				|| fileName.IEndsWith(".txt") || fileName.IEndsWith(".tka")) {
				if (Window() != nullptr)
					Window()->PostMessage(msg);
				return;
			}

			BPath path(&ref);
			BNode node(&ref);
			BNodeInfo info(&node);
			char mime[B_MIME_TYPE_LENGTH] = {0};
			info.GetType(mime);

			BString toInsert;
			if (strncmp(mime, "image/", 6) == 0) {
				toInsert.SetToFormat("![%s](%s)\n", ref.name, path.Path());
			} else {
				toInsert.SetToFormat("[%s](%s)", ref.name, path.Path());
			}
			int32 s = 0, e = 0;
			GetSelection(&s, &e);
			Insert(s, toInsert.String(), toInsert.Length());
			return;
		}
	}
	BTextView::MessageReceived(msg);
}
