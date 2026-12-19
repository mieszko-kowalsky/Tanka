#include "MarkdownRenderer.h"

#include <Font.h>
#include <InterfaceDefs.h>
#include <TextView.h>
#include <sstream>

static void AppendStyled(BTextView* view, const std::string& text,
	const BFont& font, rgb_color color)
{
	if (text.empty())
		return;

	text_run run;
	run.offset = 0;
	run.font = font;
	run.color = color;

	text_run_array runArray;
	runArray.count = 1;
	runArray.runs[0] = run;

	view->Insert(view->TextLength(), text.c_str(), text.size(), &runArray);
}

static void RenderInline(BTextView* view, const std::string& line,
	const BFont& baseFont, rgb_color baseColor)
{
	BFont boldFont(baseFont);
	boldFont.SetFace(B_BOLD_FACE);

	BFont italicFont(baseFont);
	italicFont.SetFace(B_ITALIC_FACE);

	BFont codeFont(be_fixed_font);
	codeFont.SetSize(baseFont.Size() * 0.95f);

	rgb_color codeColor = (baseColor.red < 128)
		? make_color(20, 90, 160) : make_color(130, 200, 255);

	size_t i = 0;
	std::string buffer;

	while (i < line.size()) {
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

void MarkdownRenderer::RenderToTextView(const std::string& markdown, BTextView* target)
{
	if (target == nullptr)
		return;

	target->SetText("");

	rgb_color textColor = ui_color(B_DOCUMENT_TEXT_COLOR);
	rgb_color quoteColor = tint_color(textColor, 0.7f);
	rgb_color codeColor = (textColor.red < 128)
		? make_color(30, 100, 160) : make_color(140, 210, 255);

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

	while (std::getline(stream, line)) {
		if (!line.empty() && line.back() == '\r')
			line.pop_back();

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
		} else if (line.rfind("- ", 0) == 0 || line.rfind("* ", 0) == 0) {
			AppendStyled(target, "  • ", normalFont, textColor);
			RenderInline(target, line.substr(2), normalFont, textColor);
			AppendStyled(target, "\n", normalFont, textColor);
		} else if (line == "---" || line == "***") {
			AppendStyled(target, "────────────────────────────────────\n", normalFont, quoteColor);
		} else {
			RenderInline(target, line, normalFont, textColor);
			AppendStyled(target, "\n", normalFont, textColor);
		}
	}
}
