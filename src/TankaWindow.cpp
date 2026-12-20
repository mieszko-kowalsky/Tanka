#include "TankaWindow.h"
#include "AboutWindow.h"
#include "EditorSettingsWindow.h"
#include "ExportManager.h"
#include "IconMenuItem.h"
#include "LineNumberView.h"
#include "NotebooksListView.h"
#include "NotesListView.h"
#include "MarkdownEditorView.h"
#include "MarkdownRenderer.h"
#include "NoteItem.h"
#include "NotebookDialog.h"
#include "NotebookItem.h"
#include "VectorIcons.h"

#include <Alert.h>
#include <Catalog.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "TankaWindow"
#include <File.h>
#include <FilePanel.h>
#include <Path.h>
#include <Application.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <Menu.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <ScrollView.h>
#include <SeparatorView.h>
#include <SplitView.h>
#include <StringView.h>
#include <TextControl.h>
#include <TextView.h>
#include <ToolBar.h>

class TkaRefFilter : public BRefFilter {
public:
	bool Filter(const entry_ref* ref, BNode* node, struct stat_beos* stat, const char* mimeType) override
	{
		if (node->IsDirectory())
			return true;
		BString name(ref->name);
		return name.IEndsWith(".tka");
	}
};

enum {
	MSG_NEW_NOTE = 'newn',
	MSG_DEL_NOTE = 'deln',
	MSG_PIN_NOTE = 'pnnt',
	MSG_DUP_NOTE = 'dpnt',
	MSG_MOVE_NOTE = 'mvnt',
	MSG_EXPORT_SINGLE_NOTE = 'exsn',
	MSG_EXPORT_SINGLE_DONE = 'exsd',
	MSG_NEW_NOTEBOOK = 'nwnb',
	MSG_CREATE_NOTEBOOK = 'crnb',
	MSG_RENAME_NOTEBOOK = 'rnnb',
	MSG_UPDATE_NOTEBOOK = 'upnb',
	MSG_DEL_NOTEBOOK = 'dlnb',
	MSG_EXPORT_NOTEBOOK = 'exnb',
	MSG_EXPORT_DIR_SELECTED = 'exdr',
	MSG_EXPORT_TKA = 'extk',
	MSG_EXPORT_TKA_DONE = 'extd',
	MSG_IMPORT_TKA = 'imtk',
	MSG_IMPORT_TKA_DONE = 'imtd',
	MSG_SELECT_NOTEBOOK = 'slnb',
	MSG_SELECT_NOTE = 'seln',
	MSG_SEARCH = 'srch',
	MSG_FOCUS_SEARCH = 'fsrc',
	MSG_CLEAR_SEARCH = 'csrc',
	MSG_CONTENT_CHANGED = 'cchg',
	MSG_UNDO = 'undo',
	MSG_REDO = 'redo',
	MSG_MD_BOLD = 'mdbl',
	MSG_MD_ITALIC = 'mdit',
	MSG_MD_H1 = 'mdh1',
	MSG_MD_H2 = 'mdh2',
	MSG_MD_H3 = 'mdh3',
	MSG_MD_STRIKE = 'mdst',
	MSG_MD_HIGHLIGHT = 'mdhi',
	MSG_MD_CODEBLOCK = 'mdcb',
	MSG_MD_TASK = 'mdtk',
	MSG_MD_LINK = 'mdlk',
	MSG_MD_IMAGE = 'mdim',
	MSG_MD_IMAGE_SELECTED = 'mdis',
	MSG_MD_TABLE = 'mdtb',
	MSG_MD_HR = 'mdhr',
	MSG_MD_CODE = 'mdcd',
	MSG_MD_LIST = 'mdls',
	MSG_MD_NUMLIST = 'mdnl',
	MSG_MD_QUOTE = 'mdqt',
	MSG_VIEW_SPLIT = 'vspl',
	MSG_VIEW_EDITOR = 'vedt',
	MSG_VIEW_PREVIEW = 'vprv',
	MSG_CYCLE_VIEW = 'vcyc',
	MSG_TOGGLE_NB = 'tgnb',
	MSG_TOGGLE_LIST = 'tgls',
	MSG_EDITOR_SETTINGS = 'edst',
	MSG_APPLY_EDITOR_SETTINGS = 'apes',
	MSG_LANG_AUTO = 'lnat',
	MSG_LANG_PL = 'lnpl',
	MSG_LANG_EN = 'lnen',
	MSG_ABOUT = 'abou'
};

class LiveTitleView : public BTextView {
public:
	LiveTitleView(const char* name, BHandler* target, uint32 msgWhat)
		: BTextView(name), fTarget(target), fWhat(msgWhat) {}

protected:
	void InsertText(const char* text, int32 length, int32 offset,
		const text_run_array* runs = nullptr) override
	{
		BTextView::InsertText(text, length, offset, runs);
		if (fTarget != nullptr)
			BMessenger(fTarget).SendMessage(fWhat);
	}

	void DeleteText(int32 fromOffset, int32 toOffset) override
	{
		BTextView::DeleteText(fromOffset, toOffset);
		if (fTarget != nullptr)
			BMessenger(fTarget).SendMessage(fWhat);
	}

private:
	BHandler* fTarget;
	uint32 fWhat;
};

TankaWindow::TankaWindow()
	: BWindow(BRect(50, 50, 1380, 840), "Tanka", B_TITLED_WINDOW, B_QUIT_ON_WINDOW_CLOSE),
	  fCurrentNotebookId(0),
	  fCurrentNoteId(-1),
	  fLoading(false),
	  fViewMode(VIEW_SPLIT),
	  fFormatBar(nullptr),
	  fUndoMenuItem(nullptr),
	  fRedoMenuItem(nullptr),
	  fExportPanel(nullptr),
	  fTkaSavePanel(nullptr),
	  fTkaOpenPanel(nullptr),
	  fImageOpenPanel(nullptr),
	  fSingleNoteExportPanel(nullptr)
{
	SettingsManager::Load(fSettings);
	MoveTo(fSettings.windowFrame.LeftTop());
	ResizeTo(fSettings.windowFrame.Width(), fSettings.windowFrame.Height());

	fDb.Open();
	BuildLayout();
	ApplyModernTheme();
	SetViewMode(static_cast<ViewMode>(fSettings.viewMode));
	ReloadNotebooks(0);
}

TankaWindow::~TankaWindow()
{
	SaveCurrentNote();
	delete fExportPanel;
	delete fTkaSavePanel;
	delete fTkaOpenPanel;
	delete fImageOpenPanel;
	delete fSingleNoteExportPanel;
	fSettings.windowFrame = Frame();
	fSettings.colWeight0 = fMainSplit->ItemWeight(0);
	fSettings.colWeight1 = fMainSplit->ItemWeight(1);
	fSettings.colWeight2 = fMainSplit->ItemWeight(2);
	fSettings.editorWeight0 = fEditorSplit->ItemWeight(0);
	fSettings.editorWeight1 = fEditorSplit->ItemWeight(1);
	fSettings.viewMode = static_cast<int32>(fViewMode);
	SettingsManager::Save(fSettings);
}

BMenuBar* TankaWindow::BuildMenuBar()
{
	BMenuBar* menuBar = new BMenuBar("menubar");

	BMenu* fileMenu = new BMenu(B_TRANSLATE("File"));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("New note"), new BMessage(MSG_NEW_NOTE),
		VectorIcons::Create(VICON_NEW_NOTE, 16), 'N'));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("New notebook…"), new BMessage(MSG_NEW_NOTEBOOK),
		VectorIcons::Create(VICON_NEW_NOTEBOOK, 16), 'B'));
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Delete note"), new BMessage(MSG_DEL_NOTE),
		VectorIcons::Create(VICON_DELETE, 16), 'D'));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Rename notebook…"), new BMessage(MSG_RENAME_NOTEBOOK),
		VectorIcons::Create(VICON_NEW_NOTEBOOK, 16), 'R'));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Export notebook to .md…"), new BMessage(MSG_EXPORT_NOTEBOOK),
		VectorIcons::Create(VICON_EXPORT, 16), 'E'));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Export archive (.tka)…"), new BMessage(MSG_EXPORT_TKA),
		VectorIcons::Create(VICON_EXPORT, 16), 'S'));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Import archive (.tka)…"), new BMessage(MSG_IMPORT_TKA),
		VectorIcons::Create(VICON_IMPORT, 16), 'O'));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Delete notebook"), new BMessage(MSG_DEL_NOTEBOOK),
		VectorIcons::Create(VICON_DELETE, 16)));
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Quit"), new BMessage(B_QUIT_REQUESTED),
		VectorIcons::Create(VICON_QUIT, 16), 'Q'));
	menuBar->AddItem(fileMenu);

	BMenu* editMenu = new BMenu(B_TRANSLATE("Edit"));
	fUndoMenuItem = new IconMenuItem(B_TRANSLATE("Undo"), new BMessage(MSG_UNDO),
		VectorIcons::Create(VICON_UNDO, 16), 'Z');
	fRedoMenuItem = new IconMenuItem(B_TRANSLATE("Redo"), new BMessage(MSG_REDO),
		VectorIcons::Create(VICON_REDO, 16), 'Z', B_SHIFT_KEY);
	editMenu->AddItem(fUndoMenuItem);
	editMenu->AddItem(fRedoMenuItem);
	editMenu->AddSeparatorItem();
	editMenu->AddItem(new IconMenuItem(B_TRANSLATE("Search notes"), new BMessage(MSG_FOCUS_SEARCH),
		VectorIcons::Create(VICON_SEARCH, 16), 'F'));
	editMenu->AddItem(new IconMenuItem(B_TRANSLATE("Clear search"), new BMessage(MSG_CLEAR_SEARCH),
		VectorIcons::Create(VICON_CLEAR, 16)));
	editMenu->AddSeparatorItem();
	editMenu->AddItem(new IconMenuItem(B_TRANSLATE("Editor settings…"), new BMessage(MSG_EDITOR_SETTINGS),
		VectorIcons::Create(VICON_SETTINGS, 16), ','));
	menuBar->AddItem(editMenu);

	BMenu* viewMenu = new BMenu(B_TRANSLATE("View"));
	viewMenu->AddItem(new IconMenuItem(B_TRANSLATE("Editor + Preview"), new BMessage(MSG_VIEW_SPLIT),
		VectorIcons::Create(VICON_SPLIT_VIEW, 16), '1'));
	viewMenu->AddItem(new IconMenuItem(B_TRANSLATE("Editor only"), new BMessage(MSG_VIEW_EDITOR),
		VectorIcons::Create(VICON_EDITOR_VIEW, 16), '2'));
	viewMenu->AddItem(new IconMenuItem(B_TRANSLATE("Preview only"), new BMessage(MSG_VIEW_PREVIEW),
		VectorIcons::Create(VICON_PREVIEW_VIEW, 16), '3'));
	viewMenu->AddSeparatorItem();
	viewMenu->AddItem(new IconMenuItem(B_TRANSLATE("Toggle notebooks panel"), new BMessage(MSG_TOGGLE_NB),
		VectorIcons::Create(VICON_PANEL_NOTEBOOKS, 16), '['));
	viewMenu->AddItem(new IconMenuItem(B_TRANSLATE("Toggle notes list"), new BMessage(MSG_TOGGLE_LIST),
		VectorIcons::Create(VICON_PANEL_NOTES, 16), ']'));
	viewMenu->AddSeparatorItem();
	BMenu* langMenu = new BMenu(B_TRANSLATE("Language"));
	langMenu->SetRadioMode(true);
	BMenuItem* langAuto = new IconMenuItem(B_TRANSLATE("System default"),
		new BMessage(MSG_LANG_AUTO), VectorIcons::Create(VICON_LANG, 16));
	BMenuItem* langPl = new IconMenuItem("Polski",
		new BMessage(MSG_LANG_PL), VectorIcons::Create(VICON_FLAG_PL, 16));
	BMenuItem* langEn = new IconMenuItem("English",
		new BMessage(MSG_LANG_EN), VectorIcons::Create(VICON_FLAG_EN, 16));
	if (fSettings.language == "pl") langPl->SetMarked(true);
	else if (fSettings.language == "en") langEn->SetMarked(true);
	else langAuto->SetMarked(true);
	langMenu->AddItem(langAuto);
	langMenu->AddItem(langPl);
	langMenu->AddItem(langEn);
	viewMenu->AddItem(new IconMenuItem(langMenu, VectorIcons::Create(VICON_LANG, 16)));
	menuBar->AddItem(viewMenu);

	BMenu* helpMenu = new BMenu(B_TRANSLATE("Help"));
	helpMenu->AddItem(new IconMenuItem(B_TRANSLATE("About Tanka…"), new BMessage(MSG_ABOUT),
		VectorIcons::Create(VICON_INFO, 16)));
	menuBar->AddItem(helpMenu);

	return menuBar;
}

BPrivate::BToolBar* TankaWindow::BuildToolBar()
{
	BPrivate::BToolBar* toolBar = new BPrivate::BToolBar(B_HORIZONTAL);

	toolBar->AddAction(MSG_NEW_NOTE, this, VectorIcons::Create(VICON_NEW_NOTE, 32),
		B_TRANSLATE("New note (Alt+N)"), B_TRANSLATE("New note"));
	toolBar->AddAction(MSG_NEW_NOTEBOOK, this, VectorIcons::Create(VICON_NEW_NOTEBOOK, 32),
		B_TRANSLATE("New notebook (Alt+B)"), B_TRANSLATE("Notebook"));
	toolBar->AddAction(MSG_DEL_NOTE, this, VectorIcons::Create(VICON_DELETE, 32),
		B_TRANSLATE("Delete note (Alt+D)"), B_TRANSLATE("Delete"));
	toolBar->AddSeparator();
	toolBar->AddAction(MSG_FOCUS_SEARCH, this, VectorIcons::Create(VICON_SEARCH, 32),
		B_TRANSLATE("Search (Alt+F)"), B_TRANSLATE("Search"));
	toolBar->AddSeparator();
	toolBar->AddAction(MSG_TOGGLE_NB, this, VectorIcons::Create(VICON_PANEL_NOTEBOOKS, 32),
		B_TRANSLATE("Toggle notebooks panel (Alt+[)"), B_TRANSLATE("Notebooks"));
	toolBar->AddAction(MSG_TOGGLE_LIST, this, VectorIcons::Create(VICON_PANEL_NOTES, 32),
		B_TRANSLATE("Toggle search and list panel (Alt+])"), B_TRANSLATE("List"));
	toolBar->AddAction(MSG_CYCLE_VIEW, this, VectorIcons::Create(VICON_SPLIT_VIEW, 32),
		B_TRANSLATE("Switch view: Split / Editor / Preview (Alt+1/2/3)"), B_TRANSLATE("View"));
	toolBar->AddSeparator();
	toolBar->AddAction(MSG_EDITOR_SETTINGS, this, VectorIcons::Create(VICON_SETTINGS, 32),
		B_TRANSLATE("Editor font and background settings (Alt+,)"), B_TRANSLATE("Editor"));
	toolBar->AddGlue();

	return toolBar;
}

BPrivate::BToolBar* TankaWindow::BuildFormatBar()
{
	BPrivate::BToolBar* formatBar = new BPrivate::BToolBar(B_HORIZONTAL);

	formatBar->AddAction(MSG_UNDO, this, VectorIcons::Create(VICON_UNDO, 20),
		B_TRANSLATE("Undo (Alt+Z)"));
	formatBar->AddAction(MSG_REDO, this, VectorIcons::Create(VICON_REDO, 20),
		B_TRANSLATE("Redo (Alt+Shift+Z)"));
	formatBar->AddSeparator();

	formatBar->AddAction(MSG_MD_BOLD, this, VectorIcons::Create(VICON_MD_BOLD, 20),
		B_TRANSLATE("Bold (**text**)"));
	formatBar->AddAction(MSG_MD_ITALIC, this, VectorIcons::Create(VICON_MD_ITALIC, 20),
		B_TRANSLATE("Italic (*text*)"));
	formatBar->AddAction(MSG_MD_STRIKE, this, VectorIcons::Create(VICON_MD_STRIKE, 20),
		B_TRANSLATE("Strikethrough (~~text~~)"));
	formatBar->AddAction(MSG_MD_HIGHLIGHT, this, VectorIcons::Create(VICON_MD_HIGHLIGHT, 20),
		B_TRANSLATE("Highlight (==text==)"));
	formatBar->AddSeparator();
	formatBar->AddAction(MSG_MD_H1, this, VectorIcons::Create(VICON_MD_H1, 20),
		B_TRANSLATE("Heading 1 (# Title)"));
	formatBar->AddAction(MSG_MD_H2, this, VectorIcons::Create(VICON_MD_H2, 20),
		B_TRANSLATE("Heading 2 (## Subtitle)"));
	formatBar->AddAction(MSG_MD_H3, this, VectorIcons::Create(VICON_MD_H3, 20),
		B_TRANSLATE("Heading 3 (### Section)"));
	formatBar->AddSeparator();
	formatBar->AddAction(MSG_MD_CODEBLOCK, this, VectorIcons::Create(VICON_MD_CODEBLOCK, 20),
		B_TRANSLATE("Code block (``` ... ```)"));
	formatBar->AddAction(MSG_MD_CODE, this, VectorIcons::Create(VICON_MD_CODE, 20),
		B_TRANSLATE("Inline code (`code`)"));
	formatBar->AddSeparator();
	formatBar->AddAction(MSG_MD_LIST, this, VectorIcons::Create(VICON_MD_LIST, 20),
		B_TRANSLATE("Bulleted list (- item)"));
	formatBar->AddAction(MSG_MD_NUMLIST, this, VectorIcons::Create(VICON_MD_NUMLIST, 20),
		B_TRANSLATE("Numbered list (1. item)"));
	formatBar->AddAction(MSG_MD_TASK, this, VectorIcons::Create(VICON_MD_TASK, 20),
		B_TRANSLATE("Task list (- [ ] task)"));
	formatBar->AddAction(MSG_MD_QUOTE, this, VectorIcons::Create(VICON_MD_QUOTE, 20),
		B_TRANSLATE("Blockquote (> text)"));
	formatBar->AddSeparator();
	formatBar->AddAction(MSG_MD_TABLE, this, VectorIcons::Create(VICON_MD_TABLE, 20),
		B_TRANSLATE("Insert Markdown table"));
	formatBar->AddAction(MSG_MD_LINK, this, VectorIcons::Create(VICON_MD_LINK, 20),
		B_TRANSLATE("Link ([label](https://...))"));
	formatBar->AddAction(MSG_MD_IMAGE, this, VectorIcons::Create(VICON_MD_IMAGE, 20),
		B_TRANSLATE("Insert image (![alt](path))"));
	formatBar->AddAction(MSG_MD_HR, this, VectorIcons::Create(VICON_MD_HR, 20),
		B_TRANSLATE("Horizontal rule (---)"));
	formatBar->AddGlue();

	return formatBar;
}

void TankaWindow::BuildLayout()
{
	fMenuBar = BuildMenuBar();
	fToolBar = BuildToolBar();

	// Kolumna 1: Notatniki (szersza, min 185 px)
	BStringView* nbHeader = new BStringView("nb_hdr", B_TRANSLATE("  NOTEBOOKS"));
	BFont hdrFont(be_bold_font);
	hdrFont.SetSize(hdrFont.Size() * 0.88f);
	nbHeader->SetFont(&hdrFont);

	fNotebooksList = new NotebooksListView("notebooks_list", MSG_RENAME_NOTEBOOK, MSG_EXPORT_NOTEBOOK, MSG_EXPORT_TKA, MSG_DEL_NOTEBOOK, MSG_MOVE_NOTE);
	fNotebooksList->SetSelectionMessage(new BMessage(MSG_SELECT_NOTEBOOK));
	fNotebooksList->SetInvocationMessage(new BMessage(MSG_RENAME_NOTEBOOK));
	BScrollView* nbScroll = new BScrollView("nb_scroll", fNotebooksList, 0, false, true, B_NO_BORDER);
	nbScroll->SetExplicitMinSize(BSize(155, 100));

	// Kolumna 2: Wyszukiwarka i karty notatek
	fSearchBox = new BTextControl("search", B_TRANSLATE("Search:"), "", new BMessage(MSG_SEARCH));
	fSearchBox->SetModificationMessage(new BMessage(MSG_SEARCH));

	fNotesList = new NotesListView("notes_list", fDb, MSG_PIN_NOTE, MSG_DUP_NOTE, MSG_MOVE_NOTE, MSG_EXPORT_SINGLE_NOTE, MSG_DEL_NOTE);
	fNotesList->SetSelectionMessage(new BMessage(MSG_SELECT_NOTE));
	BScrollView* listScroll = new BScrollView("list_scroll", fNotesList, 0, false, true, B_NO_BORDER);
	listScroll->SetExplicitMinSize(BSize(180, 100));

	// Kolumna 3: Tytuł, płaski pasek ikon MD, Edytor z kolorowaniem składni + Podgląd na żywo
	fTitleEdit = new LiveTitleView("title", this, MSG_CONTENT_CHANGED);
	fTitleEdit->SetWordWrap(false);
	fTitleEdit->SetInsets(14, 10, 14, 4);
	fTitleEdit->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 46));
	fTitleEdit->SetExplicitMinSize(BSize(100, 42));

	fFormatBar = BuildFormatBar();

	fBodyEdit = new MarkdownEditorView("body", this, MSG_CONTENT_CHANGED);
	fBodyEdit->SetInsets(10, 12, 14, 12);
	fLineNumbers = new LineNumberView(fBodyEdit);
	fBodyEdit->SetGutterView(fLineNumbers);
	fBodyScroll = new BScrollView("body_scroll", fBodyEdit, 0, false, true, B_NO_BORDER);

	fPreviewView = new BTextView("preview");
	fPreviewView->SetWordWrap(true);
	fPreviewView->MakeEditable(false);
	fPreviewView->SetStylable(true);
	fPreviewView->SetInsets(16, 12, 16, 12);
	fPreviewScroll = new BScrollView("preview_scroll", fPreviewView, 0, false, true, B_NO_BORDER);

	fStatusBar = new BStringView("status_bar", "");
	fStatusBar->SetExplicitMinSize(BSize(100, 22));
	fStatusBar->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 24));
	BFont stFont(be_plain_font);
	stFont.SetSize(be_plain_font->Size() * 0.85f);
	fStatusBar->SetFont(&stFont);

	fEditorSplit = new BSplitView(B_HORIZONTAL, 1.0f);
	BLayoutBuilder::Split<>(fEditorSplit)
		.AddGroup(B_HORIZONTAL, 0, fSettings.editorWeight0)
			.Add(fLineNumbers)
			.Add(fBodyScroll)
		.End()
		.Add(fPreviewScroll, fSettings.editorWeight1);

	fMainSplit = new BSplitView(B_HORIZONTAL, 1.0f);
	BLayoutBuilder::Split<>(fMainSplit)
		.AddGroup(B_VERTICAL, 4, fSettings.colWeight0)
			.AddStrut(6)
			.Add(nbHeader)
			.Add(nbScroll)
		.End()
		.AddGroup(B_VERTICAL, 6, fSettings.colWeight1)
			.AddStrut(6)
			.AddGroup(B_HORIZONTAL, 0)
				.SetInsets(8, 0, 8, 0)
				.Add(fSearchBox)
			.End()
			.Add(listScroll)
		.End()
		.AddGroup(B_VERTICAL, 0, fSettings.colWeight2)
			.Add(fTitleEdit)
			.Add(fFormatBar)
			.Add(new BSeparatorView(B_HORIZONTAL))
			.Add(fEditorSplit)
			.Add(new BSeparatorView(B_HORIZONTAL))
			.Add(fStatusBar)
		.End();

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fMenuBar)
		.Add(fToolBar)
		.Add(new BSeparatorView(B_HORIZONTAL))
		.Add(fMainSplit);
}

void TankaWindow::ApplyModernTheme()
{
	rgb_color baseBg = ui_color(B_DOCUMENT_BACKGROUND_COLOR);
	rgb_color textColor = ui_color(B_DOCUMENT_TEXT_COLOR);
	bool isDark = (baseBg.red < 128);

	rgb_color sidebarBg = isDark ? tint_color(baseBg, 0.85f) : tint_color(baseBg, 1.08f);
	rgb_color cardsListBg = isDark ? tint_color(baseBg, 0.94f) : tint_color(baseBg, 1.04f);
	rgb_color editorBg = baseBg;
	rgb_color previewBg = isDark ? tint_color(baseBg, 1.06f) : tint_color(baseBg, 0.98f);

	fNotebooksList->SetViewColor(sidebarBg);
	fNotesList->SetViewColor(cardsListBg);

	BFont titleFont(be_bold_font);
	titleFont.SetSize(be_plain_font->Size() * 1.55f);
	fTitleEdit->SetViewColor(editorBg);
	fTitleEdit->SetFontAndColor(&titleFont, B_FONT_ALL, &textColor);

	BFont edFont(be_fixed_font);
	if (!fSettings.editorFontFamily.empty())
		edFont.SetFamilyAndStyle(fSettings.editorFontFamily.c_str(), nullptr);
	edFont.SetSize(fSettings.editorFontSize);

	rgb_color customEdBg = fSettings.useCustomEditorBg ? fSettings.editorBgColor : editorBg;
	fBodyEdit->SetEditorStyle(edFont, customEdBg);
	fLineNumbers->SetEditorStyle(edFont, customEdBg);
	if (fSettings.showLineNumbers) {
		fLineNumbers->SetExplicitMinSize(BSize(42, 100));
		fLineNumbers->SetExplicitMaxSize(BSize(42, B_SIZE_UNLIMITED));
		if (fLineNumbers->IsHidden()) fLineNumbers->Show();
	} else {
		fLineNumbers->SetExplicitMinSize(BSize(0, 0));
		fLineNumbers->SetExplicitMaxSize(BSize(0, B_SIZE_UNLIMITED));
		if (!fLineNumbers->IsHidden()) fLineNumbers->Hide();
	}
	fEditorSplit->InvalidateLayout();
	fPreviewView->SetViewColor(previewBg);
}

void TankaWindow::SetViewMode(ViewMode mode)
{
	fViewMode = mode;
	switch (fViewMode) {
		case VIEW_SPLIT:
			fEditorSplit->SetItemCollapsed(0, false);
			fEditorSplit->SetItemCollapsed(1, false);
			UpdatePreview();
			break;
		case VIEW_EDITOR_ONLY:
			fEditorSplit->SetItemCollapsed(0, false);
			fEditorSplit->SetItemCollapsed(1, true);
			break;
		case VIEW_PREVIEW_ONLY:
			fEditorSplit->SetItemCollapsed(0, true);
			fEditorSplit->SetItemCollapsed(1, false);
			UpdatePreview();
			break;
	}
}

void TankaWindow::UpdateStatusBar()
{
	if (fStatusBar == nullptr)
		return;
	if (fCurrentNoteId < 0) {
		fStatusBar->SetText("");
		return;
	}

	const char* text = fBodyEdit->Text();
	int32 byteLen = fBodyEdit->TextLength();
	int32 chars = 0;
	int32 words = 0;
	int32 lines = (byteLen > 0) ? 1 : 0;
	bool inWord = false;

	for (int32 i = 0; i < byteLen; ++i) {
		unsigned char c = static_cast<unsigned char>(text[i]);
		if ((c & 0xC0) != 0x80)
			++chars;
		if (c == '\n')
			++lines;
		if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
			inWord = false;
		} else if (!inWord) {
			inWord = true;
			++words;
		}
	}

	BString status;
	status.SetToFormat(B_TRANSLATE("  Lines: %d   |   Words: %d   |   Characters: %d"),
		(int)lines, (int)words, (int)chars);
	fStatusBar->SetText(status.String());
}

void TankaWindow::UpdateUndoRedoState()
{
	bool canUndo = fBodyEdit->CanUndoAction();
	bool canRedo = fBodyEdit->CanRedoAction();
	if (fFormatBar != nullptr) {
		fFormatBar->SetActionEnabled(MSG_UNDO, canUndo);
		fFormatBar->SetActionEnabled(MSG_REDO, canRedo);
	}
	if (fUndoMenuItem != nullptr)
		fUndoMenuItem->SetEnabled(canUndo);
	if (fRedoMenuItem != nullptr)
		fRedoMenuItem->SetEnabled(canRedo);
}

void TankaWindow::UpdatePreview()
{
	if (fViewMode == VIEW_EDITOR_ONLY)
		return;

	std::string fullMd = "# ";
	fullMd += fTitleEdit->Text();
	fullMd += "\n---\n";
	fullMd += fBodyEdit->Text();
	MarkdownRenderer::RenderToTextView(fullMd, fPreviewView);
}

void TankaWindow::WrapSelection(const char* prefix, const char* suffix)
{
	int32 start = 0, finish = 0;
	fBodyEdit->GetSelection(&start, &finish);
	if (finish > start) {
		fBodyEdit->Insert(finish, suffix, strlen(suffix));
		fBodyEdit->Insert(start, prefix, strlen(prefix));
	} else {
		fBodyEdit->Insert(start, prefix, strlen(prefix));
		int32 cursor = start + strlen(prefix);
		fBodyEdit->Insert(cursor, suffix, strlen(suffix));
		fBodyEdit->Select(cursor, cursor);
	}
	fBodyEdit->MakeFocus(true);
}

void TankaWindow::PrefixLine(const char* prefix)
{
	int32 line = fBodyEdit->CurrentLine();
	int32 lineOffset = fBodyEdit->OffsetAt(line);
	fBodyEdit->Insert(lineOffset, prefix, strlen(prefix));
	fBodyEdit->MakeFocus(true);
}

void TankaWindow::MessageReceived(BMessage* msg)
{
	switch (msg->what) {
		case B_REFS_RECEIVED:
		case B_SIMPLE_DATA: {
			entry_ref ref;
			for (int32 i = 0; msg->FindRef("refs", i, &ref) == B_OK; ++i) {
				BString fileName(ref.name);
				if (fileName.IEndsWith(".tka")) {
					int32 count = ExportManager::ImportFromTankaFile(fDb, ref);
					if (count >= 0) {
						ReloadNotebooks(fCurrentNotebookId);
						ReloadNotes(fSearchBox->Text());
					}
				} else if (fileName.IEndsWith(".md") || fileName.IEndsWith(".markdown") || fileName.IEndsWith(".txt")) {
					BEntry entry(&ref, true);
					BFile file(&entry, B_READ_ONLY);
					off_t size = 0;
					if (file.InitCheck() == B_OK && file.GetSize(&size) == B_OK && size >= 0 && size < 5 * 1024 * 1024) {
						std::string content;
						if (size > 0) {
							char* rawBuf = new char[size + 1];
							ssize_t bytesRead = file.Read(rawBuf, size);
							if (bytesRead > 0) {
								rawBuf[bytesRead] = '\0';
								content.assign(rawBuf, bytesRead);
							}
							delete[] rawBuf;
						}

						BString title(ref.name);
						int32 dotPos = title.FindLast('.');
						if (dotPos > 0)
							title.Truncate(dotPos);

						int64_t targetNb = fCurrentNotebookId;
						if (targetNb <= 0) {
							auto nbs = fDb.GetNotebooks();
							targetNb = nbs.empty() ? fDb.CreateNotebook(B_TRANSLATE("General")) : nbs[0].id;
						}
						int64_t newId = fDb.CreateNote(targetNb, title.String(), content);
						if (newId > 0) {
							ReloadNotes(fSearchBox->Text());
							for (int32 n = 0; n < fNotesList->CountItems(); ++n) {
								auto* ni = dynamic_cast<NoteItem*>(fNotesList->ItemAt(n));
								if (ni != nullptr && ni->Id() == newId) {
									fNotesList->Select(n);
									break;
								}
							}
						}
					}
				}
			}
			break;
		}
		case MSG_NEW_NOTE: {
			SaveCurrentNote();
			int64_t targetNb = fCurrentNotebookId;
			if (targetNb <= 0) {
				auto nbs = fDb.GetNotebooks();
				targetNb = nbs.empty() ? fDb.CreateNotebook(B_TRANSLATE("General")) : nbs[0].id;
				if (nbs.empty()) ReloadNotebooks(0);
			}
			fDb.CreateNote(targetNb, B_TRANSLATE("New note"),
				B_TRANSLATE("Write your note in **Markdown** (*italic*, `code`):\n\n"
				"- First item\n"
				"- Second item\n\n"
				"> Quote or important note\n"));
			ReloadNotes(fSearchBox->Text());
			if (fNotesList->CountItems() > 0)
				fNotesList->Select(0);
			fTitleEdit->MakeFocus(true);
			fTitleEdit->SelectAll();
			break;
		}
		case MSG_PIN_NOTE: {
			if (fCurrentNoteId >= 0) {
				fDb.TogglePinNote(fCurrentNoteId);
				ReloadNotes(fSearchBox->Text());
			}
			break;
		}
		case MSG_DUP_NOTE: {
			if (fCurrentNoteId >= 0) {
				SaveCurrentNote();
				int64_t newId = fDb.DuplicateNote(fCurrentNoteId);
				if (newId > 0) {
					fCurrentNoteId = newId;
					ReloadNotes(fSearchBox->Text());
				}
			}
			break;
		}
		case MSG_MOVE_NOTE: {
			int64_t targetNbId = -1;
			int64_t noteId = fCurrentNoteId;
			msg->FindInt64("note_id", &noteId);
			if (noteId >= 0 && msg->FindInt64("target_nb_id", &targetNbId) == B_OK && targetNbId > 0) {
				if (noteId == fCurrentNoteId)
					SaveCurrentNote();
				fDb.MoveNote(noteId, targetNbId);
				ReloadNotes(fSearchBox->Text());
				for (int32 i = 0; i < fNotesList->CountItems(); ++i) {
					auto* ni = dynamic_cast<NoteItem*>(fNotesList->ItemAt(i));
					if (ni != nullptr && ni->Id() == noteId) {
						fNotesList->Select(i);
						break;
					}
				}
			}
			break;
		}
		case MSG_EXPORT_SINGLE_NOTE: {
			if (fCurrentNoteId < 0)
				break;
			SaveCurrentNote();
			if (fSingleNoteExportPanel == nullptr) {
				fSingleNoteExportPanel = new BFilePanel(B_SAVE_PANEL, new BMessenger(this),
					nullptr, 0, false, new BMessage(MSG_EXPORT_SINGLE_DONE));
				fSingleNoteExportPanel->Window()->SetTitle(B_TRANSLATE("Export note to Markdown (.md)"));
			}
			BString defaultName(fTitleEdit->Text());
			defaultName.Trim();
			if (defaultName.IsEmpty()) defaultName = "note";
			defaultName.ReplaceAll("/", "_");
			defaultName << ".md";
			fSingleNoteExportPanel->SetSaveText(defaultName.String());
			fSingleNoteExportPanel->Show();
			break;
		}
		case MSG_EXPORT_SINGLE_DONE: {
			entry_ref dirRef;
			const char* name = nullptr;
			if (fCurrentNoteId >= 0 && msg->FindRef("directory", &dirRef) == B_OK
				&& msg->FindString("name", &name) == B_OK) {
				if (ExportManager::ExportNoteToFile(fDb, fCurrentNoteId, dirRef, name)) {
					(new BAlert(B_TRANSLATE("Export complete"),
						B_TRANSLATE("Note exported to Markdown (.md)."),
						B_TRANSLATE("OK")))->Go();
				}
			}
			break;
		}
		case MSG_DEL_NOTE:
			DeleteCurrentNote();
			break;
		case MSG_NEW_NOTEBOOK:
			(new NotebookDialog(BMessenger(this), MSG_CREATE_NOTEBOOK))->Show();
			break;
		case MSG_CREATE_NOTEBOOK: {
			const char* name = nullptr;
			if (msg->FindString("name", &name) == B_OK && name != nullptr) {
				int64_t newId = fDb.CreateNotebook(name);
				ReloadNotebooks(newId);
			}
			break;
		}
		case MSG_RENAME_NOTEBOOK: {
			if (fCurrentNotebookId <= 0) {
				(new BAlert(B_TRANSLATE("Info"), B_TRANSLATE("Select a specific notebook to rename it."), B_TRANSLATE("OK")))->Go();
				break;
			}
			int32 idx = fNotebooksList->CurrentSelection();
			const char* currentName = "";
			if (idx >= 0) {
				auto* item = dynamic_cast<NotebookItem*>(fNotebooksList->ItemAt(idx));
				if (item != nullptr) currentName = item->Name();
			}
			(new NotebookDialog(BMessenger(this), MSG_UPDATE_NOTEBOOK,
				B_TRANSLATE("Rename notebook"), B_TRANSLATE("Save"), currentName))->Show();
			break;
		}
		case MSG_UPDATE_NOTEBOOK: {
			const char* name = nullptr;
			if (msg->FindString("name", &name) == B_OK && name != nullptr) {
				fDb.RenameNotebook(fCurrentNotebookId, name);
				ReloadNotebooks(fCurrentNotebookId);
			}
			break;
		}
		case MSG_EXPORT_NOTEBOOK: {
			SaveCurrentNote();
			if (fExportPanel == nullptr) {
				fExportPanel = new BFilePanel(B_OPEN_PANEL, new BMessenger(this),
					nullptr, B_DIRECTORY_NODE, false,
					new BMessage(MSG_EXPORT_DIR_SELECTED), nullptr, true, true);
				fExportPanel->Window()->SetTitle(B_TRANSLATE("Select folder to export .md files"));
				fExportPanel->SetButtonLabel(B_DEFAULT_BUTTON, B_TRANSLATE("Export here"));
			}
			fExportPanel->Show();
			break;
		}
		case MSG_EXPORT_DIR_SELECTED: {
			entry_ref dirRef;
			if (msg->FindRef("refs", &dirRef) == B_OK) {
				int32 count = ExportManager::ExportNotebookToDir(fDb, fCurrentNotebookId, dirRef);
				BString info;
				info.SetToFormat(B_TRANSLATE("Exported notes to Markdown (.md): %d"), (int)count);
				(new BAlert(B_TRANSLATE("Export complete"), info.String(), B_TRANSLATE("OK")))->Go();
			}
			break;
		}
		case MSG_EXPORT_TKA: {
			SaveCurrentNote();
			if (fTkaSavePanel == nullptr) {
				fTkaSavePanel = new BFilePanel(B_SAVE_PANEL, new BMessenger(this),
					nullptr, 0, false, new BMessage(MSG_EXPORT_TKA_DONE));
				fTkaSavePanel->Window()->SetTitle(B_TRANSLATE("Save notes archive (.tka)"));
				fTkaSavePanel->SetSaveText("kopia.tka");
			}
			fTkaSavePanel->Show();
			break;
		}
		case MSG_EXPORT_TKA_DONE: {
			entry_ref dirRef;
			const char* name = nullptr;
			if (msg->FindRef("directory", &dirRef) == B_OK && msg->FindString("name", &name) == B_OK) {
				int32 count = ExportManager::ExportToTankaFile(fDb, fCurrentNotebookId, dirRef, name);
				BString info;
				if (count >= 0)
					info.SetToFormat(B_TRANSLATE("Saved notes to .tka archive: %d"), (int)count);
				else
					info = B_TRANSLATE("Error while saving .tka file.");
				(new BAlert(B_TRANSLATE("Export .tka"), info.String(), B_TRANSLATE("OK")))->Go();
			}
			break;
		}
		case MSG_IMPORT_TKA: {
			SaveCurrentNote();
			if (fTkaOpenPanel == nullptr) {
				fTkaOpenPanel = new BFilePanel(B_OPEN_PANEL, new BMessenger(this),
					nullptr, B_FILE_NODE, false, new BMessage(MSG_IMPORT_TKA_DONE),
					new TkaRefFilter());
				fTkaOpenPanel->Window()->SetTitle(B_TRANSLATE("Select .tka archive file to import"));
			}
			fTkaOpenPanel->Show();
			break;
		}
		case MSG_IMPORT_TKA_DONE: {
			entry_ref fileRef;
			if (msg->FindRef("refs", &fileRef) == B_OK) {
				int32 count = ExportManager::ImportFromTankaFile(fDb, fileRef);
				BString info;
				if (count >= 0) {
					ReloadNotebooks(fCurrentNotebookId);
					ReloadNotes(fSearchBox->Text());
					info.SetToFormat(B_TRANSLATE("Imported notes from .tka archive: %d"), (int)count);
				} else {
					info = B_TRANSLATE("Invalid or corrupted .tka file.");
				}
				(new BAlert(B_TRANSLATE("Import .tka"), info.String(), B_TRANSLATE("OK")))->Go();
			}
			break;
		}
		case MSG_DEL_NOTEBOOK: {
			if (fCurrentNotebookId <= 0) {
				(new BAlert(B_TRANSLATE("Info"), B_TRANSLATE("Select a specific notebook to delete."), B_TRANSLATE("OK")))->Go();
				break;
			}
			BAlert* confirm = new BAlert(B_TRANSLATE("Delete notebook"),
				B_TRANSLATE("Are you sure you want to delete this notebook along with all its notes?"),
				B_TRANSLATE("Cancel"), B_TRANSLATE("Delete all"), nullptr, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
			if (confirm->Go() != 1)
				break;

			fCurrentNoteId = -1;
			fLoading = true;
			fTitleEdit->SetText("");
			fBodyEdit->SetPlainTextAndHighlight("");
			fPreviewView->SetText("");
			fLoading = false;

			fDb.DeleteNotebook(fCurrentNotebookId);
			fCurrentNotebookId = 0;
			ReloadNotebooks(0);
			break;
		}
		case MSG_SELECT_NOTEBOOK: {
			SaveCurrentNote();
			int32 idx = fNotebooksList->CurrentSelection();
			if (idx >= 0) {
				auto* item = dynamic_cast<NotebookItem*>(fNotebooksList->ItemAt(idx));
				if (item != nullptr) {
					fCurrentNotebookId = item->Id();
					ReloadNotes(fSearchBox->Text());
					if (fNotesList->CountItems() > 0)
						fNotesList->Select(0);
				}
			}
			break;
		}
		case MSG_SELECT_NOTE: {
			SaveCurrentNote();
			int32 index = fNotesList->CurrentSelection();
			if (index >= 0) {
				auto* item = dynamic_cast<NoteItem*>(fNotesList->ItemAt(index));
				if (item != nullptr)
					LoadNote(item->Id());
			}
			break;
		}
		case MSG_SEARCH:
			SaveCurrentNote();
			ReloadNotes(fSearchBox->Text());
			break;
		case MSG_FOCUS_SEARCH:
			fSearchBox->MakeFocus(true);
			break;
		case MSG_CLEAR_SEARCH:
			fSearchBox->SetText("");
			ReloadNotes("");
			break;
		case MSG_CONTENT_CHANGED: {
			UpdateUndoRedoState();
		UpdateStatusBar();
			if (!fLoading && fCurrentNoteId >= 0) {
				SaveCurrentNote();
				int32 index = fNotesList->CurrentSelection();
				if (index >= 0) {
					auto* item = dynamic_cast<NoteItem*>(fNotesList->ItemAt(index));
					if (item != nullptr) {
						const char* title = fTitleEdit->Text();
						item->SetTitle((title && title[0]) ? title : B_TRANSLATE("(Untitled)"));
						item->SetSnippet(fBodyEdit->Text());
						fNotesList->InvalidateItem(index);
					}
				}
			}
			break;
		}
		case MSG_UNDO:
			fBodyEdit->PerformUndo();
			UpdateUndoRedoState();
		UpdateStatusBar();
			break;
		case MSG_REDO:
			fBodyEdit->PerformRedo();
			UpdateUndoRedoState();
		UpdateStatusBar();
			break;
		case MSG_MD_BOLD:
			WrapSelection("**", "**");
			break;
		case MSG_MD_ITALIC:
			WrapSelection("*", "*");
			break;
		case MSG_MD_H1:
			PrefixLine("# ");
			break;
		case MSG_MD_H2:
			PrefixLine("## ");
			break;
		case MSG_MD_H3:
			PrefixLine("### ");
			break;
		case MSG_MD_HIGHLIGHT:
			WrapSelection("==", "==");
			break;
		case MSG_MD_NUMLIST:
			PrefixLine("1. ");
			break;
		case MSG_MD_IMAGE: {
			if (fImageOpenPanel == nullptr) {
				fImageOpenPanel = new BFilePanel(B_OPEN_PANEL, new BMessenger(this),
					nullptr, B_FILE_NODE, false, new BMessage(MSG_MD_IMAGE_SELECTED));
				fImageOpenPanel->Window()->SetTitle(B_TRANSLATE("Select image file"));
			}
			fImageOpenPanel->Show();
			break;
		}
		case MSG_MD_IMAGE_SELECTED: {
			entry_ref ref;
			if (msg->FindRef("refs", &ref) == B_OK) {
				BPath path(&ref);
				BString md;
				md.SetToFormat("![%s](%s)", ref.name, path.Path());
				int32 start = 0, finish = 0;
				fBodyEdit->GetSelection(&start, &finish);
				fBodyEdit->Insert(start, md.String(), md.Length());
				fBodyEdit->MakeFocus(true);
			}
			break;
		}
		case MSG_MD_STRIKE:
			WrapSelection("~~", "~~");
			break;
		case MSG_MD_CODEBLOCK:
			WrapSelection("```\n", "\n```");
			break;
		case MSG_MD_TASK:
			PrefixLine("- [ ] ");
			break;
		case MSG_MD_LINK:
			WrapSelection("[", "](https://)");
			break;
		case MSG_MD_TABLE:
			PrefixLine("| Kolumna 1 | Kolumna 2 |\n| --- | --- |\n| Wartość 1 | Wartość 2 |\n");
			break;
		case MSG_MD_HR:
			PrefixLine("\n---\n");
			break;
		case MSG_MD_CODE:
			WrapSelection("`", "`");
			break;
		case MSG_MD_LIST:
			PrefixLine("- ");
			break;
		case MSG_MD_QUOTE:
			PrefixLine("> ");
			break;
		case MSG_VIEW_SPLIT:
			SetViewMode(VIEW_SPLIT);
			break;
		case MSG_VIEW_EDITOR:
			SetViewMode(VIEW_EDITOR_ONLY);
			break;
		case MSG_VIEW_PREVIEW:
			SetViewMode(VIEW_PREVIEW_ONLY);
			break;
		case MSG_TOGGLE_NB:
			fMainSplit->SetItemCollapsed(0, !fMainSplit->IsItemCollapsed(0));
			break;
		case MSG_TOGGLE_LIST:
			fMainSplit->SetItemCollapsed(1, !fMainSplit->IsItemCollapsed(1));
			break;
		case MSG_CYCLE_VIEW:
			SetViewMode(static_cast<ViewMode>((fViewMode + 1) % 3));
			break;
		case MSG_EDITOR_SETTINGS: {
			(new EditorSettingsWindow(BMessenger(this), MSG_APPLY_EDITOR_SETTINGS, fSettings))->Show();
			break;
		}
		case MSG_APPLY_EDITOR_SETTINGS: {
			const char* family = nullptr;
			if (msg->FindString("ed_font_family", &family) == B_OK && family != nullptr)
				fSettings.editorFontFamily = family;
			msg->FindFloat("ed_font_size", &fSettings.editorFontSize);
			msg->FindBool("ed_use_bg", &fSettings.useCustomEditorBg);
			msg->FindColor("ed_bg_color", &fSettings.editorBgColor);
			msg->FindBool("ed_line_numbers", &fSettings.showLineNumbers);
			ApplyModernTheme();
			SettingsManager::Save(fSettings);
			break;
		}
		case MSG_LANG_AUTO:
		case MSG_LANG_PL:
		case MSG_LANG_EN: {
			if (msg->what == MSG_LANG_PL) fSettings.language = "pl";
			else if (msg->what == MSG_LANG_EN) fSettings.language = "en";
			else fSettings.language = "auto";
			SettingsManager::Save(fSettings);
			(new BAlert(B_TRANSLATE("Language"),
				B_TRANSLATE("Language preference saved. Please restart Tanka to apply the new language."),
				B_TRANSLATE("OK")))->Go();
			break;
		}
		case MSG_ABOUT: {
			(new AboutWindow())->Show();
			break;
		}
		default:
			BWindow::MessageReceived(msg);
	}
}

void TankaWindow::DeleteCurrentNote()
{
	if (fCurrentNoteId < 0)
		return;

	BAlert* confirm = new BAlert(B_TRANSLATE("Confirmation"),
		B_TRANSLATE("Are you sure you want to delete the selected note?"),
		B_TRANSLATE("Cancel"), B_TRANSLATE("Delete"), nullptr, B_WIDTH_AS_USUAL, B_WARNING_ALERT);

	if (confirm->Go() != 1)
		return;

	fDb.DeleteNote(fCurrentNoteId);
	fCurrentNoteId = -1;
	fLoading = true;
	fTitleEdit->SetText("");
	fBodyEdit->SetPlainTextAndHighlight("");
	fPreviewView->SetText("");
	fLoading = false;
	ReloadNotes(fSearchBox->Text());

	if (fNotesList->CountItems() > 0)
		fNotesList->Select(0);
}

void TankaWindow::ReloadNotebooks(int64_t selectId)
{
	for (int32 i = fNotebooksList->CountItems() - 1; i >= 0; --i)
		delete fNotebooksList->RemoveItem(i);

	fNotebooksList->AddItem(new NotebookItem(0, B_TRANSLATE("All notes")));
	auto notebooks = fDb.GetNotebooks();
	int32 selectIndex = 0;

	for (const auto& nb : notebooks) {
		fNotebooksList->AddItem(new NotebookItem(nb.id, nb.name.c_str()));
		if (nb.id == selectId)
			selectIndex = fNotebooksList->CountItems() - 1;
	}
	fNotebooksList->Select(selectIndex);
}

void TankaWindow::ReloadNotes(const char* query)
{
	for (int32 i = fNotesList->CountItems() - 1; i >= 0; --i)
		delete fNotesList->RemoveItem(i);

	auto notes = fDb.SearchNotes(fCurrentNotebookId, query ? query : "");
	for (const auto& note : notes)
		fNotesList->AddItem(new NoteItem(note.id, note.notebookId, note.title, note.snippet, note.pinned));
}

void TankaWindow::LoadNote(int64_t id)
{
	NoteData data;
	if (fDb.GetNote(id, data)) {
		fLoading = true;
		fCurrentNoteId = data.id;
		fTitleEdit->SetText(data.title.c_str());
		fBodyEdit->SetPlainTextAndHighlight(data.body.c_str());
		fLoading = false;
		UpdatePreview();
		UpdateUndoRedoState();
		UpdateStatusBar();
	}
}

void TankaWindow::SaveCurrentNote()
{
	if (fLoading || fCurrentNoteId < 0)
		return;

	fDb.UpdateNote(fCurrentNoteId, fTitleEdit->Text(), fBodyEdit->Text());
	UpdatePreview();
}
