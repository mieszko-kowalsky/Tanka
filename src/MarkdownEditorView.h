#ifndef MARKDOWN_EDITOR_VIEW_H
#define MARKDOWN_EDITOR_VIEW_H

#include <Font.h>
#include <Messenger.h>
#include <TextView.h>
#include <string>
#include <vector>

struct EditorSnapshot {
	std::string text;
	int32 selStart;
	int32 selEnd;
};

class MarkdownEditorView : public BTextView {
public:
	MarkdownEditorView(const char* name, BHandler* target, uint32 changeMsg);

	void SetGutterView(BView* gutter) { fGutter = gutter; }
	void ScrollTo(BPoint where) override;
	void MessageReceived(BMessage* msg) override;
	void SetEditorStyle(const BFont& font, rgb_color bgColor);
	void SetPlainTextAndHighlight(const char* text);
	void HighlightSyntax();
	void SetSearchHighlight(int32 start, int32 end);

	bool CanUndoAction() const { return fHistoryIndex > 0; }
	bool CanRedoAction() const { return fHistoryIndex + 1 < static_cast<int32>(fHistory.size()); }
	void PerformUndo();
	void PerformRedo();
	void ReplaceRangeWithUndo(int32 start, int32 end, const char* replacement);
	void ReplaceAllWithUndo(const char* newText);

protected:
	void InsertText(const char* text, int32 length, int32 offset,
		const text_run_array* runs = nullptr) override;
	void DeleteText(int32 fromOffset, int32 toOffset) override;

private:
	void RecordSnapshot();
	void ApplySnapshot(const EditorSnapshot& snap);

	BHandler* fTarget;
	BView* fGutter;
	uint32 fChangeMsg;
	bool fSuppressNotify;
	BFont fBaseFont;
	rgb_color fBgColor;

	std::vector<EditorSnapshot> fHistory;
	int32 fHistoryIndex;
	int32 fSearchStart;
	int32 fSearchEnd;
};

#endif // MARKDOWN_EDITOR_VIEW_H
