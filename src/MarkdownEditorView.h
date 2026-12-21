#ifndef MARKDOWN_EDITOR_VIEW_H
#define MARKDOWN_EDITOR_VIEW_H

#include "SpellChecker.h"
#include <Font.h>
#include <Messenger.h>
#include <TextView.h>
#include <string>
#include <vector>

class MarkdownEditorView : public BTextView {
public:
	MarkdownEditorView(const char* name, BHandler* target, uint32 changeMsg);

	void SetEditorStyle(const BFont& font, rgb_color bgColor);
	void SetPlainTextAndHighlight(const char* text);
	void HighlightSyntax();
	void SetSearchHighlight(int32 start, int32 end);
	void SetGutterView(BView* gutter) { fGutter = gutter; }
	void ScrollTo(BPoint where) override;
	void MouseDown(BPoint where) override;
	void MessageReceived(BMessage* msg) override;

	void SetSpellChecker(SpellChecker* checker);
	void SetSpellCheckEnabled(bool enabled);
	bool IsSpellCheckEnabled() const { return fSpellCheckEnabled; }

	bool CanUndoAction() const;
	bool CanRedoAction() const;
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
	bool FindWordBoundsAt(int32 offset, int32& outStart, int32& outEnd, std::string& outWord) const;

	BHandler* fTarget;
	uint32 fChangeMsg;
	BView* fGutter;
	bool fSuppressNotify;
	BFont fBaseFont;
	std::vector<std::string> fHistory;
	int32 fHistoryIndex;
	int32 fSearchStart;
	int32 fSearchEnd;
	SpellChecker* fSpellChecker;
	bool fSpellCheckEnabled;
};

#endif // MARKDOWN_EDITOR_VIEW_H
