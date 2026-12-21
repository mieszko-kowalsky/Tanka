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

struct TaskCheckboxSpan {
	int32 start;
	int32 end;
	int32 bodyLineIndex;
};

class MarkdownRenderer {
public:
	static void RenderToTextView(const std::string& markdown, BTextView* target,
		std::vector<WikiLinkSpan>* outLinks = nullptr,
		std::vector<TaskCheckboxSpan>* outTasks = nullptr);
};

#endif // MARKDOWN_RENDERER_H
