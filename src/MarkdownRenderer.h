#ifndef MARKDOWN_RENDERER_H
#define MARKDOWN_RENDERER_H

#include <string>

class BTextView;

class MarkdownRenderer {
public:
	static void RenderToTextView(const std::string& markdown, BTextView* target);
};

#endif // MARKDOWN_RENDERER_H
