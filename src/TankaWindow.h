#ifndef TANKA_WINDOW_H
#define TANKA_WINDOW_H

#include <Window.h>
#include "DatabaseManager.h"
#include "SettingsManager.h"

class BListView;
class BMenuBar;
class BScrollView;
class BSplitView;
class BTextControl;
class BTextView;
class MarkdownEditorView;

namespace BPrivate {
	class BToolBar;
}

enum ViewMode {
	VIEW_SPLIT = 0,
	VIEW_EDITOR_ONLY = 1,
	VIEW_PREVIEW_ONLY = 2
};

class TankaWindow : public BWindow {
public:
	TankaWindow();
	~TankaWindow() override;

	void MessageReceived(BMessage* msg) override;

private:
	void BuildLayout();
	void ApplyModernTheme();
	BMenuBar* BuildMenuBar();
	BPrivate::BToolBar* BuildToolBar();
	BPrivate::BToolBar* BuildFormatBar();

	void SetViewMode(ViewMode mode);
	void UpdatePreview();
	void WrapSelection(const char* prefix, const char* suffix);
	void PrefixLine(const char* prefix);

	void ReloadNotebooks(int64_t selectId = -1);
	void ReloadNotes(const char* query = "");
	void LoadNote(int64_t id);
	void SaveCurrentNote();
	void DeleteCurrentNote();

	DatabaseManager fDb;
	AppSettings fSettings;
	int64_t fCurrentNotebookId;
	int64_t fCurrentNoteId;
	bool fLoading;
	ViewMode fViewMode;

	BMenuBar* fMenuBar;
	BPrivate::BToolBar* fToolBar;
	BSplitView* fMainSplit;
	BSplitView* fEditorSplit;
	BListView* fNotebooksList;
	BTextControl* fSearchBox;
	BListView* fNotesList;
	BTextView* fTitleEdit;
	MarkdownEditorView* fBodyEdit;
	BTextView* fPreviewView;
	BScrollView* fBodyScroll;
	BScrollView* fPreviewScroll;
};

#endif // TANKA_WINDOW_H
