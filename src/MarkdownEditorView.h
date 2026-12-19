#ifndef MARKDOWN_EDITOR_VIEW_H
#define MARKDOWN_EDITOR_VIEW_H

#include <TextView.h>
#include <Messenger.h>

class MarkdownEditorView : public BTextView {
public:
	MarkdownEditorView(const char* name, BHandler* target, uint32 changeMsg);

	void SetPlainTextAndHighlight(const char* text);
	void HighlightSyntax();

protected:
	void InsertText(const char* text, int32 length, int32 offset,
		const text_run_array* runs = nullptr) override;
	void DeleteText(int32 fromOffset, int32 toOffset) override;

private:
	BHandler* fTarget;
	uint32 fChangeMsg;
	bool fSuppressNotify;
};

#endif // MARKDOWN_EDITOR_VIEW_H
