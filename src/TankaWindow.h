#ifndef TANKA_WINDOW_H
#define TANKA_WINDOW_H

#include <Window.h>
#include "DatabaseManager.h"
#include "SettingsManager.h"
#include "SpellChecker.h"

class BFilePanel;
class BListView;
class NotebooksListView;
class NotesListView;
class BMenuBar;
class BMenuItem;
class BStringView;
class BScrollView;
class BSplitView;
class BTextControl;
class BTextView;
class LineNumberView;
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
	void DispatchMessage(BMessage* message, BHandler* handler) override;
	bool QuitRequested() override;

private:
	void BuildLayout();
	void ApplyModernTheme();
	BMenuBar* BuildMenuBar();
	BPrivate::BToolBar* BuildToolBar();
	BPrivate::BToolBar* BuildFormatBar();

	void SetViewMode(ViewMode mode);
	void UpdatePreview();
	void UpdateUndoRedoState();
	void UpdateStatusBar();
	void WrapSelection(const char* prefix, const char* suffix);
	void PrefixLine(const char* prefix);

	void ReloadNotebooks(int64_t selectId = -1);
	void ReloadTags();
	void ReloadNotes(const char* query = "");
	void LoadNote(int64_t id);
	void SaveCurrentNote();
	void DeleteCurrentNote();

	DatabaseManager fDb;
	SpellChecker fSpellChecker;
	AppSettings fSettings;
	int64_t fCurrentNotebookId;
	std::string fCurrentTag;
	int64_t fCurrentNoteId;
	bool fLoading;
	ViewMode fViewMode;

	BMenuBar* fMenuBar;
	BPrivate::BToolBar* fToolBar;
	BPrivate::BToolBar* fFormatBar;
	BView* fFindBar;
	BTextControl* fFindInput;
	BTextControl* fReplaceInput;
	BMenuItem* fUndoMenuItem;
	BMenuItem* fRedoMenuItem;
	BSplitView* fMainSplit;
	BSplitView* fEditorSplit;
	NotebooksListView* fNotebooksList;
	BListView* fTagsList;
	BFilePanel* fExportPanel;
	BFilePanel* fTkaSavePanel;
	BFilePanel* fTkaOpenPanel;
	BFilePanel* fImageOpenPanel;
	BFilePanel* fSingleNoteExportPanel;
	BFilePanel* fHtmlExportPanel;
	BFilePanel* fPdfExportPanel;
	BTextControl* fSearchBox;
	NotesListView* fNotesList;
	BTextView* fTitleEdit;
	LineNumberView* fLineNumbers;
	MarkdownEditorView* fBodyEdit;
	BTextView* fPreviewView;
	BStringView* fStatusBar;
	BScrollView* fBodyScroll;
	BScrollView* fPreviewScroll;
};

#endif // TANKA_WINDOW_H
