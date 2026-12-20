#ifndef MARKDOWN_RENDERER_H
#define MARKDOWN_RENDERER_H

#include <SupportDefs.h>
#include <string>
#include <vector>

class BTextView;

struct WikiLinkSpan {
	int32 start;
	int32 end;
	std::string title;
};

class MarkdownRenderer {
public:
	static void RenderToTextView(const std::string& markdown, BTextView* target,
		std::vector<WikiLinkSpan>* outLinks = nullptr);
};

#endif // MARKDOWN_RENDERER_H
