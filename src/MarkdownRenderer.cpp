#include "MarkdownRenderer.h"

#include <Font.h>
#include <InterfaceDefs.h>
#include <TextView.h>
#include <cstring>
#include <Bitmap.h>
#include <TranslationUtils.h>
#include <View.h>

class InlineImageView : public BView {
public:
	InlineImageView(BBitmap* bmp, BPoint where, float width, float height)
		: BView(BRect(where.x, where.y, where.x + width, where.y + height),
			"md_img", B_FOLLOW_LEFT | B_FOLLOW_TOP, B_WILL_DRAW),
		  fBitmap(bmp)
	{
		SetViewColor(ui_color(B_DOCUMENT_BACKGROUND_COLOR));
	}

	~InlineImageView() override
	{
		delete fBitmap;
	}

	void Draw(BRect updateRect) override
	{
		if (fBitmap != nullptr) {
			SetDrawingMode(B_OP_ALPHA);
			SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			DrawBitmap(fBitmap, fBitmap->Bounds(), Bounds());
		}
	}

private:
	BBitmap* fBitmap;
};

static void ClearChildImages(BTextView* target)
{
	for (int32 i = target->CountChildren() - 1; i >= 0; --i) {
		BView* child = target->ChildAt(i);
		if (child != nullptr && strcmp(child->Name(), "md_img") == 0) {
			target->RemoveChild(child);
			delete child;
		}
	}
}

#include <cctype>
#include <sstream>

static void AppendStyled(BTextView* view, const std::string& text,
	const BFont& font, rgb_color color)
{
	if (text.empty())
		return;

	text_run run;
	run.offset = 0;
	run.font = font;
	run.font.SetEncoding(B_UNICODE_UTF8);
	run.color = color;

	text_run_array runArray;
	runArray.count = 1;
	runArray.runs[0] = run;

	view->Insert(view->TextLength(), text.c_str(), text.size(), &runArray);
}

static void RenderInline(BTextView* view, const std::string& line,
	const BFont& baseFont, rgb_color baseColor, std::vector<WikiLinkSpan>* outLinks)
{
	bool isDark = (baseColor.red >= 128);

	BFont boldFont(baseFont);
	boldFont.SetFace(B_BOLD_FACE);

	BFont italicFont(baseFont);
	italicFont.SetFace(B_ITALIC_FACE);

	BFont strikeFont(baseFont);
	strikeFont.SetFace(B_STRIKEOUT_FACE);

	BFont linkFont(baseFont);
	linkFont.SetFace(B_UNDERSCORE_FACE);

	BFont codeFont(be_fixed_font);
	codeFont.SetSize(baseFont.Size() * 0.95f);

	rgb_color codeColor = isDark ? make_color(130, 200, 255) : make_color(20, 90, 160);
	rgb_color strikeColor = tint_color(baseColor, isDark ? B_DARKEN_2_TINT : B_LIGHTEN_2_TINT);
	rgb_color linkColor = isDark ? make_color(99, 179, 237) : make_color(20, 100, 190);

	size_t i = 0;
	std::string buffer;

	while (i < line.size()) {
		if (i + 1 < line.size() && line[i] == '!' && line[i + 1] == '[') {
			size_t closeB = line.find(']', i + 2);
			if (closeB != std::string::npos && closeB + 1 < line.size() && line[closeB + 1] == '(') {
				size_t closeP = line.find(')', closeB + 2);
				if (closeP != std::string::npos) {
					AppendStyled(view, buffer, baseFont, baseColor);
					buffer.clear();
					std::string alt = line.substr(i + 2, closeB - (i + 2));
					std::string src = line.substr(closeB + 2, closeP - (closeB + 2));
					BBitmap* bmp = (!src.empty() && src[0] == '/')
						? BTranslationUtils::GetBitmap(src.c_str()) : nullptr;
					if (bmp != nullptr && bmp->IsValid()) {
						float origW = bmp->Bounds().Width() + 1.0f;
						float origH = bmp->Bounds().Height() + 1.0f;
						float maxW = 400.0f;
						float scale = (origW > maxW) ? (maxW / origW) : 1.0f;
						float dispW = origW * scale;
						float dispH = origH * scale;

						AppendStyled(view, "\n", baseFont, baseColor);
						BPoint pt = view->PointAt(view->TextLength());
						view->AddChild(new InlineImageView(bmp, BPoint(pt.x + 8.0f, pt.y + 4.0f), dispW, dispH));

						font_height fh;
						baseFont.GetHeight(&fh);
						float lineH = fh.ascent + fh.descent + fh.leading;
						int32 emptyLines = static_cast<int32>((dispH + 12.0f) / (lineH > 1.0f ? lineH : 14.0f)) + 1;
						for (int32 l = 0; l < emptyLines; ++l)
							AppendStyled(view, "\n", baseFont, baseColor);
					} else {
						delete bmp;
						AppendStyled(view, "[Image: " + (alt.empty() ? src : alt) + "]", boldFont, codeColor);
					}
					i = closeP + 1;
					continue;
				}
			}
		}
		if (i + 1 < line.size() && line[i] == '=' && line[i + 1] == '=') {
			size_t end = line.find("==", i + 2);
			if (end != std::string::npos) {
				AppendStyled(view, buffer, baseFont, baseColor);
				buffer.clear();
				rgb_color hiCol = isDark ? make_color(246, 224, 94) : make_color(180, 115, 0);
				AppendStyled(view, line.substr(i + 2, end - (i + 2)), boldFont, hiCol);
				i = end + 2;
				continue;
			}
		}
		if (i + 1 < line.size() && line[i] == '[' && line[i + 1] == '^') {
			size_t end = line.find(']', i + 2);
			if (end != std::string::npos) {
				AppendStyled(view, buffer, baseFont, baseColor);
				buffer.clear();
				AppendStyled(view, line.substr(i, end - i + 1), boldFont, linkColor);
				i = end + 1;
				continue;
			}
		}
		if (i + 1 < line.size() && line[i] == '*' && line[i + 1] == '*') {
			size_t end = line.find("**", i + 2);
			if (end != std::string::npos) {
				AppendStyled(view, buffer, baseFont, baseColor);
				buffer.clear();
				AppendStyled(view, line.substr(i + 2, end - (i + 2)), boldFont, baseColor);
				i = end + 2;
				continue;
			}
		}
		if (i + 1 < line.size() && line[i] == '~' && line[i + 1] == '~') {
			size_t end = line.find("~~", i + 2);
			if (end != std::string::npos) {
				AppendStyled(view, buffer, baseFont, baseColor);
				buffer.clear();
				AppendStyled(view, line.substr(i + 2, end - (i + 2)), strikeFont, strikeColor);
				i = end + 2;
				continue;
			}
		}
		if (i + 1 < line.size() && line[i] == '[' && line[i + 1] == '[') {
			size_t end = line.find("]]", i + 2);
			if (end != std::string::npos) {
				AppendStyled(view, buffer, baseFont, baseColor);
				buffer.clear();
				std::string noteTitle = line.substr(i + 2, end - (i + 2));
				BFont wikiFont(linkFont);
				wikiFont.SetFace(B_BOLD_FACE | B_UNDERSCORE_FACE);
				int32 linkStart = view->TextLength();
				AppendStyled(view, noteTitle, wikiFont, linkColor);
				int32 linkEnd = view->TextLength();
				if (outLinks != nullptr)
					outLinks->push_back({ linkStart, linkEnd, noteTitle });
				i = end + 2;
				continue;
			}
		}
		if (line[i] == '[') {
			size_t closeBracket = line.find(']', i + 1);
			if (closeBracket != std::string::npos && closeBracket + 1 < line.size()
				&& line[closeBracket + 1] == '(') {
				size_t closeParen = line.find(')', closeBracket + 2);
				if (closeParen != std::string::npos) {
					AppendStyled(view, buffer, baseFont, baseColor);
					buffer.clear();
					std::string label = line.substr(i + 1, closeBracket - (i + 1));
					std::string url = line.substr(closeBracket + 2, closeParen - (closeBracket + 2));
					AppendStyled(view, label, linkFont, linkColor);
					if (!url.empty())
						AppendStyled(view, " (" + url + ")", baseFont, strikeColor);
					i = closeParen + 1;
					continue;
				}
			}
		}
		if (line[i] == '`') {
			size_t end = line.find('`', i + 1);
			if (end != std::string::npos) {
				AppendStyled(view, buffer, baseFont, baseColor);
				buffer.clear();
				AppendStyled(view, line.substr(i + 1, end - (i + 1)), codeFont, codeColor);
				i = end + 1;
				continue;
			}
		}
		if (line[i] == '*') {
			size_t end = line.find('*', i + 1);
			if (end != std::string::npos && end > i + 1) {
				AppendStyled(view, buffer, baseFont, baseColor);
				buffer.clear();
				AppendStyled(view, line.substr(i + 1, end - (i + 1)), italicFont, baseColor);
				i = end + 1;
				continue;
			}
		}
		buffer += line[i];
		++i;
	}
	AppendStyled(view, buffer, baseFont, baseColor);
}

#include <vector>

static std::vector<std::string> SplitTableRow(const std::string& row)
{
	std::vector<std::string> cells;
	std::string s = row;
	if (!s.empty() && s.front() == '|') s.erase(0, 1);
	if (!s.empty() && s.back() == '|') s.pop_back();

	size_t start = 0;
	while (true) {
		size_t pos = s.find('|', start);
		std::string cell = (pos == std::string::npos) ? s.substr(start) : s.substr(start, pos - start);
		size_t first = cell.find_first_not_of(" \t");
		size_t last = cell.find_last_not_of(" \t");
		if (first == std::string::npos)
			cells.push_back("");
		else
			cells.push_back(cell.substr(first, last - first + 1));

		if (pos == std::string::npos)
			break;
		start = pos + 1;
	}
	return cells;
}

static bool IsSeparatorRow(const std::vector<std::string>& cells)
{
	if (cells.empty()) return false;
	for (const auto& c : cells) {
		if (c.empty()) return false;
		for (char ch : c) {
			if (ch != '-' && ch != ':') return false;
		}
	}
	return true;
}

static void RenderTableBlock(BTextView* target, const std::vector<std::string>& rawRows,
	const BFont& baseFont, rgb_color textColor, rgb_color borderColor)
{
	std::vector<std::vector<std::string>> rows;
	size_t maxCols = 0;
	for (const auto& r : rawRows) {
		auto cells = SplitTableRow(r);
		if (cells.size() > maxCols) maxCols = cells.size();
		rows.push_back(cells);
	}
	if (maxCols == 0) return;

	std::vector<size_t> colWidths(maxCols, 3);
	for (const auto& r : rows) {
		if (IsSeparatorRow(r)) continue;
		for (size_t c = 0; c < r.size(); ++c) {
			// Liczymy znaki UTF-8 w przybliżeniu po punktach kodowych
			size_t ulen = 0;
			for (unsigned char ch : r[c]) {
				if ((ch & 0xC0) != 0x80) ++ulen;
			}
			if (ulen > colWidths[c]) colWidths[c] = ulen;
		}
	}

	BFont tableFont(be_fixed_font);
	tableFont.SetSize(baseFont.Size() * 0.95f);
	BFont tableBold(tableFont);
	tableBold.SetFace(B_BOLD_FACE);

	for (size_t rIdx = 0; rIdx < rows.size(); ++rIdx) {
		const auto& r = rows[rIdx];
		if (IsSeparatorRow(r)) {
			std::string sep = "  ";
			for (size_t c = 0; c < maxCols; ++c) {
				sep += std::string(colWidths[c] + 2, '-');
				if (c + 1 < maxCols) sep += "+";
			}
			AppendStyled(target, sep + "\n", tableFont, borderColor);
			continue;
		}

		AppendStyled(target, "  ", tableFont, textColor);
		for (size_t c = 0; c < maxCols; ++c) {
			std::string val = (c < r.size()) ? r[c] : "";
			size_t ulen = 0;
			for (unsigned char ch : val) {
				if ((ch & 0xC0) != 0x80) ++ulen;
			}
			std::string padded = " " + val + std::string(colWidths[c] - ulen + 1, ' ');
			AppendStyled(target, padded, (rIdx == 0) ? tableBold : tableFont, textColor);
			if (c + 1 < maxCols)
				AppendStyled(target, "|", tableFont, borderColor);
		}
		AppendStyled(target, "\n", tableFont, textColor);
	}
}

void MarkdownRenderer::RenderToTextView(const std::string& markdown, BTextView* target, std::vector<WikiLinkSpan>* outLinks, std::vector<TaskCheckboxSpan>* outTasks)
{
	if (target == nullptr)
		return;

	if (outLinks != nullptr) outLinks->clear();
	if (outTasks != nullptr) outTasks->clear();
	ClearChildImages(target);
	target->SetText("");

	rgb_color textColor = ui_color(B_DOCUMENT_TEXT_COLOR);
	bool isDark = (textColor.red >= 128);
	rgb_color quoteColor = tint_color(textColor, 0.7f);
	rgb_color codeColor = isDark ? make_color(140, 210, 255) : make_color(30, 100, 160);
	rgb_color taskDoneColor = isDark ? make_color(104, 211, 145) : make_color(35, 130, 75);

	BFont normalFont(be_plain_font);
	float baseSize = normalFont.Size();

	BFont h1Font(be_bold_font);
	h1Font.SetSize(baseSize * 1.6f);

	BFont h2Font(be_bold_font);
	h2Font.SetSize(baseSize * 1.35f);

	BFont h3Font(be_bold_font);
	h3Font.SetSize(baseSize * 1.15f);

	BFont quoteFont(be_plain_font);
	quoteFont.SetFace(B_ITALIC_FACE);

	std::istringstream stream(markdown);
	std::string line;
	bool inCodeBlock = false;
	int32 mdLineNum = 0;
	std::vector<std::string> tableBuffer;

	while (std::getline(stream, line)) {
		struct LineInc { int32& n; ~LineInc() { ++n; } } lineInc{mdLineNum};
		if (!line.empty() && line.back() == '\r')
			line.pop_back();

		if (!inCodeBlock && line.size() >= 2 && line[0] == '|') {
			tableBuffer.push_back(line);
			continue;
		} else if (!tableBuffer.empty()) {
			RenderTableBlock(target, tableBuffer, normalFont, textColor, quoteColor);
			tableBuffer.clear();
		}

		if (line.rfind("```", 0) == 0) {
			inCodeBlock = !inCodeBlock;
			continue;
		}
		if (inCodeBlock) {
			AppendStyled(target, "    " + line + "\n", *be_fixed_font, codeColor);
			continue;
		}
		if (line.rfind("### ", 0) == 0) {
			AppendStyled(target, line.substr(4) + "\n", h3Font, textColor);
		} else if (line.rfind("## ", 0) == 0) {
			AppendStyled(target, line.substr(3) + "\n", h2Font, textColor);
		} else if (line.rfind("# ", 0) == 0) {
			AppendStyled(target, line.substr(2) + "\n", h1Font, textColor);
		} else if (line.rfind("> ", 0) == 0) {
			AppendStyled(target, "│ " + line.substr(2) + "\n", quoteFont, quoteColor);
		} else if (line.rfind("- [x] ", 0) == 0 || line.rfind("- [X] ", 0) == 0) {
			int32 cbStart = target->TextLength();
			AppendStyled(target, "  ☑ ", normalFont, taskDoneColor);
			int32 cbEnd = target->TextLength();
			if (outTasks != nullptr && mdLineNum >= 2)
				outTasks->push_back({ cbStart, cbEnd, mdLineNum - 2 });
			RenderInline(target, line.substr(6), normalFont, textColor, outLinks);
			AppendStyled(target, "\n", normalFont, textColor);
		} else if (line.rfind("- [ ] ", 0) == 0) {
			int32 cbStart = target->TextLength();
			AppendStyled(target, "  ☐ ", normalFont, textColor);
			int32 cbEnd = target->TextLength();
			if (outTasks != nullptr && mdLineNum >= 2)
				outTasks->push_back({ cbStart, cbEnd, mdLineNum - 2 });
			RenderInline(target, line.substr(6), normalFont, textColor, outLinks);
			AppendStyled(target, "\n", normalFont, textColor);
		} else if (line.rfind("- ", 0) == 0 || line.rfind("* ", 0) == 0) {
			AppendStyled(target, "  • ", normalFont, textColor);
			RenderInline(target, line.substr(2), normalFont, textColor, outLinks);
			AppendStyled(target, "\n", normalFont, textColor);
		} else if (line.size() >= 3 && std::isdigit(static_cast<unsigned char>(line[0]))) {
			size_t dEnd = 1;
			while (dEnd < line.size() && std::isdigit(static_cast<unsigned char>(line[dEnd]))) ++dEnd;
			if (dEnd + 1 < line.size() && line[dEnd] == '.' && line[dEnd + 1] == ' ') {
				AppendStyled(target, "  " + line.substr(0, dEnd + 2), normalFont, taskDoneColor);
				RenderInline(target, line.substr(dEnd + 2), normalFont, textColor, outLinks);
				AppendStyled(target, "\n", normalFont, textColor);
			} else {
				RenderInline(target, line, normalFont, textColor, outLinks);
				AppendStyled(target, "\n", normalFont, textColor);
			}
		} else if (line.rfind("[^", 0) == 0 && line.find("]: ") != std::string::npos) {
			size_t sep = line.find("]: ");
			AppendStyled(target, line.substr(0, sep + 2), quoteFont, codeColor);
			RenderInline(target, line.substr(sep + 3), quoteFont, quoteColor, outLinks);
			AppendStyled(target, "\n", normalFont, textColor);
		} else if (line == "---" || line == "***") {
			AppendStyled(target, "────────────────────────────────────\n", normalFont, quoteColor);
		} else {
			RenderInline(target, line, normalFont, textColor, outLinks);
			AppendStyled(target, "\n", normalFont, textColor);
		}
	}
	if (!tableBuffer.empty())
		RenderTableBlock(target, tableBuffer, normalFont, textColor, quoteColor);
}
