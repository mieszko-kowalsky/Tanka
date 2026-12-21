#include "MarkdownEditorView.h"
#include "IconMenuItem.h"
#include "VectorIcons.h"

#include <Catalog.h>
#include <Clipboard.h>
#include <Entry.h>
#include <InterfaceDefs.h>
#include <MenuItem.h>
#include <NodeInfo.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <String.h>
#include <Window.h>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "MarkdownEditorView"

enum {
	MSG_CTX_UNDO = 'cxun',
	MSG_CTX_REDO = 'cxrd',
	MSG_CTX_CUT = 'cxct',
	MSG_CTX_COPY = 'cxcp',
	MSG_CTX_PASTE = 'cxps',
	MSG_CTX_SELECT_ALL = 'cxsa',
	MSG_CTX_FIND_REPLACE = 'cxfr',
	MSG_CTX_TOGGLE_SPELL = 'cxts',
	MSG_CTX_SPELL_REPLACE = 'cxsr',
	MSG_CTX_SPELL_ADD = 'cxad'
};

MarkdownEditorView::MarkdownEditorView(const char* name, BHandler* target, uint32 changeMsg)
	: BTextView(name),
	  fTarget(target),
	  fChangeMsg(changeMsg),
	  fGutter(nullptr),
	  fSuppressNotify(false),
	  fBaseFont(be_fixed_font),
	  fHistoryIndex(-1),
	  fSearchStart(-1),
	  fSearchEnd(-1),
	  fSpellChecker(nullptr),
	  fSpellCheckEnabled(true)
{
	SetStylable(true);
	SetWordWrap(true);
	SetDoesUndo(false);
}

void MarkdownEditorView::SetSpellChecker(SpellChecker* checker)
{
	fSpellChecker = checker;
	HighlightSyntax();
}

void MarkdownEditorView::SetSpellCheckEnabled(bool enabled)
{
	fSpellCheckEnabled = enabled;
	HighlightSyntax();
}

void MarkdownEditorView::ScrollTo(BPoint where)
{
	BTextView::ScrollTo(where);
	if (fGutter != nullptr)
		fGutter->Invalidate();
}

void MarkdownEditorView::SetEditorStyle(const BFont& font, rgb_color bgColor)
{
	fBaseFont = font;
	SetViewColor(bgColor);
	HighlightSyntax();
}

void MarkdownEditorView::SetPlainTextAndHighlight(const char* text)
{
	fSuppressNotify = true;
	SetText(text ? text : "");
	fSuppressNotify = false;

	fHistory.clear();
	fHistory.push_back(Text());
	fHistoryIndex = 0;

	HighlightSyntax();
	if (fGutter != nullptr)
		fGutter->Invalidate();
}

void MarkdownEditorView::RecordSnapshot()
{
	std::string current(Text());
	if (fHistoryIndex >= 0 && fHistoryIndex < static_cast<int32>(fHistory.size())
		&& fHistory[fHistoryIndex] == current) {
		return;
	}

	if (fHistoryIndex + 1 < static_cast<int32>(fHistory.size()))
		fHistory.resize(fHistoryIndex + 1);

	fHistory.push_back(current);
	if (fHistory.size() > 80)
		fHistory.erase(fHistory.begin());

	fHistoryIndex = static_cast<int32>(fHistory.size()) - 1;
}

bool MarkdownEditorView::CanUndoAction() const
{
	return fHistoryIndex > 0;
}

bool MarkdownEditorView::CanRedoAction() const
{
	return fHistoryIndex >= 0 && fHistoryIndex + 1 < static_cast<int32>(fHistory.size());
}

void MarkdownEditorView::PerformUndo()
{
	if (!CanUndoAction())
		return;
	--fHistoryIndex;
	fSuppressNotify = true;
	SetText(fHistory[fHistoryIndex].c_str());
	fSuppressNotify = false;
	HighlightSyntax();
	if (fGutter != nullptr)
		fGutter->Invalidate();
	if (fTarget != nullptr)
		BMessenger(fTarget).SendMessage(fChangeMsg);
}

void MarkdownEditorView::PerformRedo()
{
	if (!CanRedoAction())
		return;
	++fHistoryIndex;
	fSuppressNotify = true;
	SetText(fHistory[fHistoryIndex].c_str());
	fSuppressNotify = false;
	HighlightSyntax();
	if (fGutter != nullptr)
		fGutter->Invalidate();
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

		if (ch == '`' && afterPos >= 3
			&& buf[afterPos - 2] == '`' && buf[afterPos - 3] == '`') {
			if (afterPos < total && buf[afterPos] == '`')
				BTextView::DeleteText(afterPos, afterPos + 1);
			const char* closingBlock = "\n\n```";
			BTextView::InsertText(closingBlock, 5, afterPos, nullptr);
			Select(afterPos + 1, afterPos + 1);
		} else if (ch == '`' && (afterPos == 1 || buf[afterPos - 2] != '`')) {
			BTextView::InsertText("`", 1, afterPos, nullptr);
			Select(afterPos, afterPos);
		} else if (ch == '[') {
			BTextView::InsertText("]", 1, afterPos, nullptr);
			Select(afterPos, afterPos);
		} else if (ch == '(') {
			BTextView::InsertText(")", 1, afterPos, nullptr);
			Select(afterPos, afterPos);
		} else if (ch == '*') {
			if (afterPos >= 2 && buf[afterPos - 2] == '*' && afterPos < total && buf[afterPos] == '*') {
				BTextView::InsertText("*", 1, afterPos, nullptr);
				Select(afterPos, afterPos);
			} else if (afterPos == 1 || buf[afterPos - 2] != '*') {
				BTextView::InsertText("*", 1, afterPos, nullptr);
				Select(afterPos, afterPos);
			}
		} else if (ch == '~' && afterPos >= 2 && buf[afterPos - 2] == '~') {
			BTextView::InsertText("~~", 2, afterPos, nullptr);
			Select(afterPos, afterPos);
		} else if (ch == '=' && afterPos >= 2 && buf[afterPos - 2] == '=') {
			BTextView::InsertText("==", 2, afterPos, nullptr);
			Select(afterPos, afterPos);
		} else if (ch == '\n' && offset > 0) {
			int32 prevLineStart = offset - 1;
			while (prevLineStart > 0 && buf[prevLineStart - 1] != '\n')
				--prevLineStart;
			std::string prevLine(buf + prevLineStart, offset - prevLineStart);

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
	if (fGutter != nullptr)
		fGutter->Invalidate();
	if (fTarget != nullptr)
		BMessenger(fTarget).SendMessage(fChangeMsg);
}

void MarkdownEditorView::DeleteText(int32 fromOffset, int32 toOffset)
{
	BTextView::DeleteText(fromOffset, toOffset);
	if (!fSuppressNotify) {
		HighlightSyntax();
		RecordSnapshot();
		if (fGutter != nullptr)
			fGutter->Invalidate();
		if (fTarget != nullptr)
			BMessenger(fTarget).SendMessage(fChangeMsg);
	}
}

static bool IsWordCharUTF8(unsigned char c)
{
	if (c >= 0x80)
		return true;
	return std::isalpha(c) != 0;
}

bool MarkdownEditorView::FindWordBoundsAt(int32 offset, int32& outStart, int32& outEnd, std::string& outWord) const
{
	const char* buf = Text();
	int32 len = TextLength();
	if (buf == nullptr || offset < 0 || offset > len)
		return false;

	int32 pos = offset;
	if (pos == len && pos > 0)
		--pos;
	if (pos > 0 && !IsWordCharUTF8(static_cast<unsigned char>(buf[pos]))
		&& IsWordCharUTF8(static_cast<unsigned char>(buf[pos - 1]))) {
		--pos;
	}
	if (!IsWordCharUTF8(static_cast<unsigned char>(buf[pos])))
		return false;

	int32 s = pos;
	while (s > 0 && IsWordCharUTF8(static_cast<unsigned char>(buf[s - 1])))
		--s;
	int32 e = pos + 1;
	while (e < len && IsWordCharUTF8(static_cast<unsigned char>(buf[e])))
		++e;

	outStart = s;
	outEnd = e;
	outWord.assign(buf + s, e - s);
	return !outWord.empty();
}

void MarkdownEditorView::HighlightSyntax()
{
	int32 totalLen = TextLength();
	const char* buf = Text();
	rgb_color bg = ViewColor();
	bool isDark = (bg.red < 128);

	rgb_color textCol = isDark ? make_color(232, 236, 242) : make_color(30, 34, 42);
	rgb_color hCol = isDark ? make_color(100, 185, 255) : make_color(15, 95, 195);
	rgb_color boldCol = isDark ? make_color(255, 210, 120) : make_color(165, 85, 10);
	rgb_color italicCol = isDark ? make_color(195, 165, 255) : make_color(115, 55, 185);
	rgb_color codeCol = isDark ? make_color(130, 225, 165) : make_color(20, 130, 65);
	rgb_color quoteCol = isDark ? make_color(155, 165, 180) : make_color(105, 115, 130);
	rgb_color listCol = isDark ? make_color(255, 145, 120) : make_color(195, 65, 35);
	rgb_color linkCol = isDark ? make_color(95, 215, 235) : make_color(10, 125, 165);
	rgb_color spellErrCol = isDark ? make_color(255, 105, 105) : make_color(210, 35, 35);
	rgb_color matchCol = isDark ? make_color(255, 130, 90) : make_color(210, 40, 40);

	BFont normalFont(fBaseFont);
	BFont boldFont(fBaseFont);
	boldFont.SetFace(B_BOLD_FACE);
	BFont italicFont(fBaseFont);
	italicFont.SetFace(B_ITALIC_FACE);
	BFont strikeFont(fBaseFont);
	strikeFont.SetFace(B_STRIKEOUT_FACE);
	BFont h1Font(boldFont);
	h1Font.SetSize(fBaseFont.Size() * 1.25f);
	BFont h2Font(boldFont);
	h2Font.SetSize(fBaseFont.Size() * 1.12f);
	BFont codeBoldFont(boldFont);
	BFont spellNormFont(normalFont);
	spellNormFont.SetFace(B_UNDERSCORE_FACE);
	BFont spellHeadFont(boldFont);
	spellHeadFont.SetFace(B_BOLD_FACE | B_UNDERSCORE_FACE);
	BFont matchFont(boldFont);
	matchFont.SetFace(B_BOLD_FACE | B_UNDERSCORE_FACE);

	if (totalLen == 0) {
		SetFontAndColor(0, 0, &normalFont, B_FONT_ALL, &textCol);
		return;
	}

	enum StyleId : uint8_t {
		ST_NORMAL = 0,
		ST_H1,
		ST_H2,
		ST_H3,
		ST_BOLD,
		ST_ITALIC,
		ST_STRIKE,
		ST_CODE,
		ST_CODE_BOLD,
		ST_QUOTE,
		ST_LIST,
		ST_LINK,
		ST_TAG,
		ST_SPELL_NORM,
		ST_SPELL_HEAD,
		ST_MATCH,
		ST_COUNT
	};

	const BFont* fonts[ST_COUNT] = {
		&normalFont, &h1Font, &h2Font, &boldFont, &boldFont, &italicFont, &strikeFont,
		&normalFont, &codeBoldFont, &italicFont, &boldFont, &normalFont, &boldFont,
		&spellNormFont, &spellHeadFont, &matchFont
	};
	const rgb_color colors[ST_COUNT] = {
		textCol, hCol, hCol, hCol, boldCol, italicCol, quoteCol,
		codeCol, codeCol, quoteCol, listCol, linkCol, quoteCol,
		spellErrCol, spellErrCol, matchCol
	};

	std::vector<uint8_t> map(totalLen, ST_NORMAL);
	auto paint = [&](int32 s, int32 e, uint8_t st) {
		if (s < 0) s = 0;
		if (e > totalLen) e = totalLen;
		for (int32 k = s; k < e; ++k)
			map[k] = st;
	};

	int32 pos = 0;
	bool inCodeBlock = false;
	bool spellReady = (fSpellCheckEnabled && fSpellChecker != nullptr && fSpellChecker->IsAvailable());

	while (pos < totalLen) {
		int32 lineEnd = pos;
		while (lineEnd < totalLen && buf[lineEnd] != '\n')
			++lineEnd;

		int32 lineLen = lineEnd - pos;
		if (lineLen >= 3 && buf[pos] == '`' && buf[pos + 1] == '`' && buf[pos + 2] == '`') {
			inCodeBlock = !inCodeBlock;
			paint(pos, lineEnd, ST_CODE_BOLD);
		} else if (inCodeBlock) {
			paint(pos, lineEnd, ST_CODE);
		} else if (lineLen > 0) {
			bool isHeading = false;
			if (lineLen >= 4 && strncmp(buf + pos, "### ", 4) == 0) {
				paint(pos, lineEnd, ST_H3);
				isHeading = true;
			} else if (lineLen >= 3 && strncmp(buf + pos, "## ", 3) == 0) {
				paint(pos, lineEnd, ST_H2);
				isHeading = true;
			} else if (lineLen >= 2 && strncmp(buf + pos, "# ", 2) == 0) {
				paint(pos, lineEnd, ST_H1);
				isHeading = true;
			} else if (buf[pos] == '>') {
				paint(pos, lineEnd, ST_QUOTE);
			} else if (lineLen >= 6 && (strncmp(buf + pos, "- [ ] ", 6) == 0
				|| strncmp(buf + pos, "- [x] ", 6) == 0 || strncmp(buf + pos, "- [X] ", 6) == 0)) {
				paint(pos, pos + 6, ST_LINK);
			} else if (lineLen >= 2 && (strncmp(buf + pos, "- ", 2) == 0
				|| strncmp(buf + pos, "* ", 2) == 0)) {
				paint(pos, pos + 2, ST_LIST);
			} else if (buf[pos] >= '0' && buf[pos] <= '9') {
				int32 d = pos;
				while (d < lineEnd && buf[d] >= '0' && buf[d] <= '9') ++d;
				if (d + 1 < lineEnd && buf[d] == '.' && buf[d + 1] == ' ')
					paint(pos, d + 2, ST_LIST);
			} else if (buf[pos] == '|') {
				paint(pos, lineEnd, ST_LINK);
			}

			if (spellReady) {
				int32 sIdx = pos;
				bool inInlineCode = false;
				while (sIdx < lineEnd) {
					if (buf[sIdx] == '`') {
						inInlineCode = !inInlineCode;
						++sIdx;
						continue;
					}
					if (inInlineCode) {
						++sIdx;
						continue;
					}
					if (sIdx + 7 < lineEnd && (strncmp(buf + sIdx, "http://", 7) == 0
						|| strncmp(buf + sIdx, "https://", 8) == 0)) {
						while (sIdx < lineEnd && buf[sIdx] != ' ' && buf[sIdx] != ')')
							++sIdx;
						continue;
					}
					if (IsWordCharUTF8(static_cast<unsigned char>(buf[sIdx]))) {
						int32 wStart = sIdx;
						while (sIdx < lineEnd && IsWordCharUTF8(static_cast<unsigned char>(buf[sIdx])))
							++sIdx;
						std::string word(buf + wStart, sIdx - wStart);
						if (!fSpellChecker->CheckWord(word))
							paint(wStart, sIdx, isHeading ? ST_SPELL_HEAD : ST_SPELL_NORM);
					} else {
						++sIdx;
					}
				}
			}

			for (int32 i = pos; i < lineEnd; ++i) {
				if (buf[i] == '`') {
					int32 end = i + 1;
					while (end < lineEnd && buf[end] != '`') ++end;
					if (end < lineEnd) {
						paint(i, end + 1, ST_CODE);
						i = end;
						continue;
					}
				}
				if (i + 1 < lineEnd && buf[i] == '*' && buf[i + 1] == '*') {
					int32 end = i + 2;
					while (end + 1 < lineEnd && !(buf[end] == '*' && buf[end + 1] == '*')) ++end;
					if (end + 1 < lineEnd) {
						paint(i, end + 2, ST_BOLD);
						i = end + 1;
						continue;
					}
				}
				if (i + 1 < lineEnd && buf[i] == '~' && buf[i + 1] == '~') {
					int32 end = i + 2;
					while (end + 1 < lineEnd && !(buf[end] == '~' && buf[end + 1] == '~')) ++end;
					if (end + 1 < lineEnd) {
						paint(i, end + 2, ST_STRIKE);
						i = end + 1;
						continue;
					}
				}
				if (i + 1 < lineEnd && buf[i] == '=' && buf[i + 1] == '=') {
					int32 end = i + 2;
					while (end + 1 < lineEnd && !(buf[end] == '=' && buf[end + 1] == '=')) ++end;
					if (end + 1 < lineEnd) {
						paint(i, end + 2, ST_LIST);
						i = end + 1;
						continue;
					}
				}
				if (buf[i] == '*' && (i + 1 < lineEnd && buf[i + 1] != '*')) {
					int32 end = i + 1;
					while (end < lineEnd && buf[end] != '*') ++end;
					if (end < lineEnd) {
						paint(i, end + 1, ST_ITALIC);
						i = end;
						continue;
					}
				}
				if (buf[i] == '#' && (i == pos || buf[i - 1] == ' ' || buf[i - 1] == '\t')
					&& i + 1 < lineEnd && buf[i + 1] != '#' && buf[i + 1] != ' ') {
					int32 tEnd = i + 1;
					while (tEnd < lineEnd && buf[tEnd] != ' ' && buf[tEnd] != '\t'
						&& buf[tEnd] != ',' && buf[tEnd] != '.') {
						++tEnd;
					}
					paint(i, tEnd, ST_TAG);
					i = tEnd - 1;
					continue;
				}
				if (i + 1 < lineEnd && buf[i] == '[' && buf[i + 1] == '[') {
					int32 end = i + 2;
					while (end + 1 < lineEnd && !(buf[end] == ']' && buf[end + 1] == ']')) ++end;
					if (end + 1 < lineEnd) {
						paint(i, end + 2, ST_LINK);
						i = end + 1;
						continue;
					}
				}
				if (buf[i] == '[') {
					int32 closeB = i + 1;
					while (closeB < lineEnd && buf[closeB] != ']') ++closeB;
					if (closeB + 2 < lineEnd && buf[closeB + 1] == '(') {
						int32 closeP = closeB + 2;
						while (closeP < lineEnd && buf[closeP] != ')') ++closeP;
						if (closeP < lineEnd) {
							paint(i, closeP + 1, ST_LINK);
							i = closeP;
							continue;
						}
					}
				}
			}
		}

		pos = lineEnd + 1;
	}

	if (fSearchStart >= 0 && fSearchEnd > fSearchStart && fSearchEnd <= totalLen)
		paint(fSearchStart, fSearchEnd, ST_MATCH);

	// Zliczenie przedziałów stylów i zastosowanie jednym wywołaniem SetRunArray
	int32 runCount = 1;
	for (int32 i = 1; i < totalLen; ++i) {
		if (map[i] != map[i - 1])
			++runCount;
	}

	size_t allocSize = sizeof(text_run_array) + (runCount - 1) * sizeof(text_run);
	text_run_array* array = static_cast<text_run_array*>(malloc(allocSize));
	if (array != nullptr) {
		array->count = runCount;
		int32 rIdx = 0;
		array->runs[0].offset = 0;
		array->runs[0].font = *fonts[map[0]];
		array->runs[0].color = colors[map[0]];
		for (int32 i = 1; i < totalLen; ++i) {
			if (map[i] != map[i - 1]) {
				++rIdx;
				array->runs[rIdx].offset = i;
				array->runs[rIdx].font = *fonts[map[i]];
				array->runs[rIdx].color = colors[map[i]];
			}
		}
		SetRunArray(0, totalLen, array);
		free(array);
	}
}

void MarkdownEditorView::SetSearchHighlight(int32 start, int32 end)
{
	fSearchStart = start;
	fSearchEnd = end;
	HighlightSyntax();
}

void MarkdownEditorView::MouseDown(BPoint where)
{
	uint32 buttons = 0;
	BPoint curPos;
	GetMouse(&curPos, &buttons, false);

	if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		int32 clickOffset = OffsetAt(where);
		int32 selStart = 0, selEnd = 0;
		GetSelection(&selStart, &selEnd);

		BPopUpMenu* menu = new BPopUpMenu("editor_context", false, false);

		int32 wStart = -1, wEnd = -1;
		std::string clickedWord;
		if (fSpellCheckEnabled && fSpellChecker != nullptr && fSpellChecker->IsAvailable()
			&& FindWordBoundsAt(clickOffset, wStart, wEnd, clickedWord)) {
			if (!fSpellChecker->CheckWord(clickedWord)) {
				auto suggestions = fSpellChecker->Suggest(clickedWord);
				int32 maxSug = suggestions.size() > 6 ? 6 : static_cast<int32>(suggestions.size());
				if (maxSug > 0) {
					for (int32 i = 0; i < maxSug; ++i) {
						BMessage* sugMsg = new BMessage(MSG_CTX_SPELL_REPLACE);
						sugMsg->AddInt32("start", wStart);
						sugMsg->AddInt32("end", wEnd);
						sugMsg->AddString("word", suggestions[i].c_str());
						menu->AddItem(new IconMenuItem(suggestions[i].c_str(), sugMsg,
							VectorIcons::Create(VICON_SPELL_CHECK, 16)));
					}
				} else {
					BMenuItem* noSug = new BMenuItem(B_TRANSLATE("(No spelling suggestions)"), nullptr);
					noSug->SetEnabled(false);
					menu->AddItem(noSug);
				}

				BMessage* addMsg = new BMessage(MSG_CTX_SPELL_ADD);
				addMsg->AddString("word", clickedWord.c_str());
				BString addLabel;
				addLabel.SetToFormat(B_TRANSLATE("Add \"%s\" to dictionary"), clickedWord.c_str());
				menu->AddItem(new IconMenuItem(addLabel.String(), addMsg,
					VectorIcons::Create(VICON_NEW_NOTE, 16)));
				menu->AddSeparatorItem();
			}
		}

		BMenuItem* undoItem = new IconMenuItem(B_TRANSLATE("Undo"), new BMessage(MSG_CTX_UNDO),
			VectorIcons::Create(VICON_UNDO, 16), 'Z');
		undoItem->SetEnabled(CanUndoAction());
		menu->AddItem(undoItem);

		BMenuItem* redoItem = new IconMenuItem(B_TRANSLATE("Redo"), new BMessage(MSG_CTX_REDO),
			VectorIcons::Create(VICON_REDO, 16), 'Z', B_SHIFT_KEY);
		redoItem->SetEnabled(CanRedoAction());
		menu->AddItem(redoItem);

		menu->AddSeparatorItem();

		bool hasSelection = (selEnd > selStart);
		BMenuItem* cutItem = new IconMenuItem(B_TRANSLATE("Cut"), new BMessage(MSG_CTX_CUT),
			VectorIcons::Create(VICON_CUT, 16), 'X');
		cutItem->SetEnabled(hasSelection);
		menu->AddItem(cutItem);

		BMenuItem* copyItem = new IconMenuItem(B_TRANSLATE("Copy"), new BMessage(MSG_CTX_COPY),
			VectorIcons::Create(VICON_COPY, 16), 'C');
		copyItem->SetEnabled(hasSelection);
		menu->AddItem(copyItem);

		bool canPaste = false;
		if (be_clipboard->Lock()) {
			BMessage* clipData = be_clipboard->Data();
			if (clipData != nullptr && clipData->HasData("text/plain", B_MIME_TYPE))
				canPaste = true;
			be_clipboard->Unlock();
		}
		BMenuItem* pasteItem = new IconMenuItem(B_TRANSLATE("Paste"), new BMessage(MSG_CTX_PASTE),
			VectorIcons::Create(VICON_PASTE, 16), 'V');
		pasteItem->SetEnabled(canPaste);
		menu->AddItem(pasteItem);

		menu->AddSeparatorItem();

		menu->AddItem(new IconMenuItem(B_TRANSLATE("Select all"), new BMessage(MSG_CTX_SELECT_ALL),
			VectorIcons::Create(VICON_SELECT_ALL, 16), 'A'));

		menu->AddItem(new IconMenuItem(B_TRANSLATE("Find & Replace…"), new BMessage(MSG_CTX_FIND_REPLACE),
			VectorIcons::Create(VICON_SEARCH, 16), 'H'));

		menu->AddSeparatorItem();

		BMenuItem* spellToggle = new IconMenuItem(B_TRANSLATE("Check spelling"),
			new BMessage(MSG_CTX_TOGGLE_SPELL), VectorIcons::Create(VICON_SPELL_CHECK, 16));
		spellToggle->SetMarked(fSpellCheckEnabled);
		menu->AddItem(spellToggle);

		menu->SetTargetForItems(this);
		ConvertToScreen(&where);
		menu->Go(where, true, true, true);
		return;
	}

	BTextView::MouseDown(where);
}

void MarkdownEditorView::MessageReceived(BMessage* msg)
{
	switch (msg->what) {
		case MSG_CTX_UNDO: PerformUndo(); return;
		case MSG_CTX_REDO: PerformRedo(); return;
		case MSG_CTX_CUT: Cut(be_clipboard); return;
		case MSG_CTX_COPY: Copy(be_clipboard); return;
		case MSG_CTX_PASTE: Paste(be_clipboard); return;
		case MSG_CTX_SELECT_ALL: SelectAll(); return;
		case MSG_CTX_FIND_REPLACE:
			if (Window() != nullptr) Window()->PostMessage('tgfb');
			return;
		case MSG_CTX_TOGGLE_SPELL:
			SetSpellCheckEnabled(!fSpellCheckEnabled);
			return;
		case MSG_CTX_SPELL_REPLACE: {
			int32 s = 0, e = 0;
			const char* word = nullptr;
			if (msg->FindInt32("start", &s) == B_OK && msg->FindInt32("end", &e) == B_OK
				&& msg->FindString("word", &word) == B_OK && word != nullptr) {
				ReplaceRangeWithUndo(s, e, word);
			}
			return;
		}
		case MSG_CTX_SPELL_ADD: {
			const char* word = nullptr;
			if (msg->FindString("word", &word) == B_OK && word != nullptr && fSpellChecker != nullptr) {
				fSpellChecker->AddUserWord(word);
				HighlightSyntax();
			}
			return;
		}
		case B_SIMPLE_DATA: {
			entry_ref ref;
			if (msg->FindRef("refs", &ref) == B_OK) {
				BString fileName(ref.name);
				if (fileName.IEndsWith(".md") || fileName.IEndsWith(".markdown")
					|| fileName.IEndsWith(".txt") || fileName.IEndsWith(".tka")) {
					if (Window() != nullptr) Window()->PostMessage(msg);
					return;
				}
				BPath path(&ref);
				BNode node(&ref);
				BNodeInfo info(&node);
				char mime[B_MIME_TYPE_LENGTH] = {0};
				info.GetType(mime);
				BString toInsert;
				if (strncmp(mime, "image/", 6) == 0)
					toInsert.SetToFormat("![%s](%s)\n", ref.name, path.Path());
				else
					toInsert.SetToFormat("[%s](%s)", ref.name, path.Path());
				int32 s = 0, e = 0;
				GetSelection(&s, &e);
				Insert(s, toInsert.String(), toInsert.Length());
				return;
			}
			break;
		}
		default: break;
	}
	BTextView::MessageReceived(msg);
}
