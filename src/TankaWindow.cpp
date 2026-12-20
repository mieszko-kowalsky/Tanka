#include "TankaWindow.h"
#include "AboutWindow.h"
#include "EditorSettingsWindow.h"
#include "ExportManager.h"
#include "IconMenuItem.h"
#include "LineNumberView.h"
#include "NotebooksListView.h"
#include "MarkdownEditorView.h"
#include "MarkdownRenderer.h"
#include "NoteItem.h"
#include "NotebookDialog.h"
#include "NotebookItem.h"
#include "VectorIcons.h"

#include <Alert.h>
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
	  fImageOpenPanel(nullptr)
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

	BMenu* fileMenu = new BMenu("Plik");
	fileMenu->AddItem(new IconMenuItem("Nowa notatka", new BMessage(MSG_NEW_NOTE),
		VectorIcons::Create(VICON_NEW_NOTE, 16), 'N'));
	fileMenu->AddItem(new IconMenuItem("Nowy notatnik…", new BMessage(MSG_NEW_NOTEBOOK),
		VectorIcons::Create(VICON_NEW_NOTEBOOK, 16), 'B'));
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new IconMenuItem("Usuń notatkę", new BMessage(MSG_DEL_NOTE),
		VectorIcons::Create(VICON_DELETE, 16), 'D'));
	fileMenu->AddItem(new IconMenuItem("Zmień nazwę notatnika…", new BMessage(MSG_RENAME_NOTEBOOK),
		VectorIcons::Create(VICON_NEW_NOTEBOOK, 16), 'R'));
	fileMenu->AddItem(new IconMenuItem("Eksportuj notatnik do .md…", new BMessage(MSG_EXPORT_NOTEBOOK),
		VectorIcons::Create(VICON_EXPORT, 16), 'E'));
	fileMenu->AddItem(new IconMenuItem("Eksportuj archiwum (.tka)…", new BMessage(MSG_EXPORT_TKA),
		VectorIcons::Create(VICON_EXPORT, 16), 'S'));
	fileMenu->AddItem(new IconMenuItem("Importuj archiwum (.tka)…", new BMessage(MSG_IMPORT_TKA),
		VectorIcons::Create(VICON_IMPORT, 16), 'O'));
	fileMenu->AddItem(new IconMenuItem("Usuń notatnik", new BMessage(MSG_DEL_NOTEBOOK),
		VectorIcons::Create(VICON_DELETE, 16)));
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new IconMenuItem("Zakończ", new BMessage(B_QUIT_REQUESTED),
		VectorIcons::Create(VICON_QUIT, 16), 'Q'));
	menuBar->AddItem(fileMenu);

	BMenu* editMenu = new BMenu("Edycja");
	fUndoMenuItem = new IconMenuItem("Cofnij", new BMessage(MSG_UNDO),
		VectorIcons::Create(VICON_UNDO, 16), 'Z');
	fRedoMenuItem = new IconMenuItem("Ponów", new BMessage(MSG_REDO),
		VectorIcons::Create(VICON_REDO, 16), 'Z', B_SHIFT_KEY);
	editMenu->AddItem(fUndoMenuItem);
	editMenu->AddItem(fRedoMenuItem);
	editMenu->AddSeparatorItem();
	editMenu->AddItem(new IconMenuItem("Szukaj w notatkach", new BMessage(MSG_FOCUS_SEARCH),
		VectorIcons::Create(VICON_SEARCH, 16), 'F'));
	editMenu->AddItem(new IconMenuItem("Wyczyść wyszukiwanie", new BMessage(MSG_CLEAR_SEARCH),
		VectorIcons::Create(VICON_CLEAR, 16)));
	editMenu->AddSeparatorItem();
	editMenu->AddItem(new IconMenuItem("Ustawienia edytora…", new BMessage(MSG_EDITOR_SETTINGS),
		VectorIcons::Create(VICON_SETTINGS, 16), ','));
	menuBar->AddItem(editMenu);

	BMenu* viewMenu = new BMenu("Widok");
	viewMenu->AddItem(new IconMenuItem("Edytor + Podgląd", new BMessage(MSG_VIEW_SPLIT),
		VectorIcons::Create(VICON_SPLIT_VIEW, 16), '1'));
	viewMenu->AddItem(new IconMenuItem("Tylko edytor", new BMessage(MSG_VIEW_EDITOR),
		VectorIcons::Create(VICON_EDITOR_VIEW, 16), '2'));
	viewMenu->AddItem(new IconMenuItem("Tylko podgląd", new BMessage(MSG_VIEW_PREVIEW),
		VectorIcons::Create(VICON_PREVIEW_VIEW, 16), '3'));
	viewMenu->AddSeparatorItem();
	viewMenu->AddItem(new IconMenuItem("Pokaż/ukryj notatniki", new BMessage(MSG_TOGGLE_NB),
		VectorIcons::Create(VICON_PANEL_NOTEBOOKS, 16), '['));
	viewMenu->AddItem(new IconMenuItem("Pokaż/ukryj listę notatek", new BMessage(MSG_TOGGLE_LIST),
		VectorIcons::Create(VICON_PANEL_NOTES, 16), ']'));
	menuBar->AddItem(viewMenu);

	BMenu* helpMenu = new BMenu("Pomoc");
	helpMenu->AddItem(new IconMenuItem("O programie Tanka…", new BMessage(MSG_ABOUT),
		VectorIcons::Create(VICON_INFO, 16)));
	menuBar->AddItem(helpMenu);

	return menuBar;
}

BPrivate::BToolBar* TankaWindow::BuildToolBar()
{
	BPrivate::BToolBar* toolBar = new BPrivate::BToolBar(B_HORIZONTAL);

	toolBar->AddAction(MSG_NEW_NOTE, this, VectorIcons::Create(VICON_NEW_NOTE, 32),
		"Nowa notatka (Alt+N)", "Nowa notatka");
	toolBar->AddAction(MSG_NEW_NOTEBOOK, this, VectorIcons::Create(VICON_NEW_NOTEBOOK, 32),
		"Nowy notatnik (Alt+B)", "Notatnik");
	toolBar->AddAction(MSG_DEL_NOTE, this, VectorIcons::Create(VICON_DELETE, 32),
		"Usuń notatkę (Alt+D)", "Usuń");
	toolBar->AddSeparator();
	toolBar->AddAction(MSG_FOCUS_SEARCH, this, VectorIcons::Create(VICON_SEARCH, 32),
		"Szukaj (Alt+F)", "Szukaj");
	toolBar->AddSeparator();
	toolBar->AddAction(MSG_TOGGLE_NB, this, VectorIcons::Create(VICON_PANEL_NOTEBOOKS, 32),
		"Pokaż/ukryj panel notatników (Alt+[)", "Notatniki");
	toolBar->AddAction(MSG_TOGGLE_LIST, this, VectorIcons::Create(VICON_PANEL_NOTES, 32),
		"Pokaż/ukryj panel wyszukiwania i listy (Alt+])", "Lista");
	toolBar->AddAction(MSG_CYCLE_VIEW, this, VectorIcons::Create(VICON_SPLIT_VIEW, 32),
		"Przełącz widok edytora: Podzielony / Edytor / Podgląd (Alt+1/2/3)", "Widok");
	toolBar->AddSeparator();
	toolBar->AddAction(MSG_EDITOR_SETTINGS, this, VectorIcons::Create(VICON_SETTINGS, 32),
		"Ustawienia czcionki i tła edytora (Alt+,)", "Edytor");
	toolBar->AddGlue();

	return toolBar;
}

BPrivate::BToolBar* TankaWindow::BuildFormatBar()
{
	BPrivate::BToolBar* formatBar = new BPrivate::BToolBar(B_HORIZONTAL);

	formatBar->AddAction(MSG_UNDO, this, VectorIcons::Create(VICON_UNDO, 20),
		"Cofnij (Alt+Z)");
	formatBar->AddAction(MSG_REDO, this, VectorIcons::Create(VICON_REDO, 20),
		"Ponów (Alt+Shift+Z)");
	formatBar->AddSeparator();

	formatBar->AddAction(MSG_MD_BOLD, this, VectorIcons::Create(VICON_MD_BOLD, 20),
		"Pogrubienie (**tekst**)");
	formatBar->AddAction(MSG_MD_ITALIC, this, VectorIcons::Create(VICON_MD_ITALIC, 20),
		"Kursywa (*tekst*)");
	formatBar->AddAction(MSG_MD_STRIKE, this, VectorIcons::Create(VICON_MD_STRIKE, 20),
		"Przekreślenie (~~tekst~~)");
	formatBar->AddAction(MSG_MD_HIGHLIGHT, this, VectorIcons::Create(VICON_MD_HIGHLIGHT, 20),
		"Wyróżnienie (==tekst==)");
	formatBar->AddSeparator();
	formatBar->AddAction(MSG_MD_H1, this, VectorIcons::Create(VICON_MD_H1, 20),
		"Nagłówek 1 (# Tytuł)");
	formatBar->AddAction(MSG_MD_H2, this, VectorIcons::Create(VICON_MD_H2, 20),
		"Nagłówek 2 (## Podtytuł)");
	formatBar->AddAction(MSG_MD_H3, this, VectorIcons::Create(VICON_MD_H3, 20),
		"Nagłówek 3 (### Sekcja)");
	formatBar->AddSeparator();
	formatBar->AddAction(MSG_MD_CODEBLOCK, this, VectorIcons::Create(VICON_MD_CODEBLOCK, 20),
		"Blok kodu (``` ... ```)");
	formatBar->AddAction(MSG_MD_CODE, this, VectorIcons::Create(VICON_MD_CODE, 20),
		"Kod w linii (`kod`)");
	formatBar->AddSeparator();
	formatBar->AddAction(MSG_MD_LIST, this, VectorIcons::Create(VICON_MD_LIST, 20),
		"Lista punktowana (- punkt)");
	formatBar->AddAction(MSG_MD_NUMLIST, this, VectorIcons::Create(VICON_MD_NUMLIST, 20),
		"Lista numerowana (1. punkt)");
	formatBar->AddAction(MSG_MD_TASK, this, VectorIcons::Create(VICON_MD_TASK, 20),
		"Lista zadań (- [ ] zadanie)");
	formatBar->AddAction(MSG_MD_QUOTE, this, VectorIcons::Create(VICON_MD_QUOTE, 20),
		"Cytat (> tekst)");
	formatBar->AddSeparator();
	formatBar->AddAction(MSG_MD_TABLE, this, VectorIcons::Create(VICON_MD_TABLE, 20),
		"Wstaw tabelę Markdown");
	formatBar->AddAction(MSG_MD_LINK, this, VectorIcons::Create(VICON_MD_LINK, 20),
		"Link ([opis](https://...))");
	formatBar->AddAction(MSG_MD_IMAGE, this, VectorIcons::Create(VICON_MD_IMAGE, 20),
		"Wstaw obrazek (![opis](ścieżka))");
	formatBar->AddAction(MSG_MD_HR, this, VectorIcons::Create(VICON_MD_HR, 20),
		"Linia oddzielająca (---)");
	formatBar->AddGlue();

	return formatBar;
}

void TankaWindow::BuildLayout()
{
	fMenuBar = BuildMenuBar();
	fToolBar = BuildToolBar();

	// Kolumna 1: Notatniki (szersza, min 185 px)
	BStringView* nbHeader = new BStringView("nb_hdr", "  NOTATNIKI");
	BFont hdrFont(be_bold_font);
	hdrFont.SetSize(hdrFont.Size() * 0.88f);
	nbHeader->SetFont(&hdrFont);

	fNotebooksList = new NotebooksListView("notebooks_list", MSG_RENAME_NOTEBOOK, MSG_EXPORT_NOTEBOOK, MSG_EXPORT_TKA, MSG_DEL_NOTEBOOK);
	fNotebooksList->SetSelectionMessage(new BMessage(MSG_SELECT_NOTEBOOK));
	fNotebooksList->SetInvocationMessage(new BMessage(MSG_RENAME_NOTEBOOK));
	BScrollView* nbScroll = new BScrollView("nb_scroll", fNotebooksList, 0, false, true, B_NO_BORDER);
	nbScroll->SetExplicitMinSize(BSize(155, 100));

	// Kolumna 2: Wyszukiwarka i karty notatek
	fSearchBox = new BTextControl("search", "Szukaj:", "", new BMessage(MSG_SEARCH));
	fSearchBox->SetModificationMessage(new BMessage(MSG_SEARCH));

	fNotesList = new BListView("notes_list", B_SINGLE_SELECTION_LIST, B_WILL_DRAW | B_NAVIGABLE | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE);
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
		case MSG_NEW_NOTE: {
			SaveCurrentNote();
			int64_t targetNb = fCurrentNotebookId;
			if (targetNb <= 0) {
				auto nbs = fDb.GetNotebooks();
				targetNb = nbs.empty() ? fDb.CreateNotebook("Ogólne") : nbs[0].id;
				if (nbs.empty()) ReloadNotebooks(0);
			}
			fDb.CreateNote(targetNb, "Nowa notatka",
				"Wpisz treść w **Markdown** (*kursywa*, `kod`):\n\n"
				"- Pierwszy punkt\n"
				"- Drugi punkt\n\n"
				"> Cytat lub ważna uwaga\n");
			ReloadNotes(fSearchBox->Text());
			if (fNotesList->CountItems() > 0)
				fNotesList->Select(0);
			fTitleEdit->MakeFocus(true);
			fTitleEdit->SelectAll();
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
				(new BAlert("Info", "Wybierz konkretny notatnik, aby zmienić jego nazwę.", "OK"))->Go();
				break;
			}
			int32 idx = fNotebooksList->CurrentSelection();
			const char* currentName = "";
			if (idx >= 0) {
				auto* item = dynamic_cast<NotebookItem*>(fNotebooksList->ItemAt(idx));
				if (item != nullptr) currentName = item->Name();
			}
			(new NotebookDialog(BMessenger(this), MSG_UPDATE_NOTEBOOK,
				"Zmień nazwę notatnika", "Zapisz", currentName))->Show();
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
				fExportPanel->Window()->SetTitle("Wybierz folder eksportu plików .md");
				fExportPanel->SetButtonLabel(B_DEFAULT_BUTTON, "Eksportuj tutaj");
			}
			fExportPanel->Show();
			break;
		}
		case MSG_EXPORT_DIR_SELECTED: {
			entry_ref dirRef;
			if (msg->FindRef("refs", &dirRef) == B_OK) {
				int32 count = ExportManager::ExportNotebookToDir(fDb, fCurrentNotebookId, dirRef);
				BString info;
				info.SetToFormat("Wyeksportowano notatek do formatu Markdown (.md): %d", (int)count);
				(new BAlert("Eksport zakończony", info.String(), "OK"))->Go();
			}
			break;
		}
		case MSG_EXPORT_TKA: {
			SaveCurrentNote();
			if (fTkaSavePanel == nullptr) {
				fTkaSavePanel = new BFilePanel(B_SAVE_PANEL, new BMessenger(this),
					nullptr, 0, false, new BMessage(MSG_EXPORT_TKA_DONE));
				fTkaSavePanel->Window()->SetTitle("Zapisz archiwum notatek (.tka)");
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
					info.SetToFormat("Zapisano notatek w archiwum .tka: %d", (int)count);
				else
					info = "Błąd podczas zapisywania pliku .tka.";
				(new BAlert("Eksport .tka", info.String(), "OK"))->Go();
			}
			break;
		}
		case MSG_IMPORT_TKA: {
			SaveCurrentNote();
			if (fTkaOpenPanel == nullptr) {
				fTkaOpenPanel = new BFilePanel(B_OPEN_PANEL, new BMessenger(this),
					nullptr, B_FILE_NODE, false, new BMessage(MSG_IMPORT_TKA_DONE),
					new TkaRefFilter());
				fTkaOpenPanel->Window()->SetTitle("Wybierz plik archiwum .tka do importu");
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
					info.SetToFormat("Zaimportowano notatek z archiwum .tka: %d", (int)count);
				} else {
					info = "Nieprawidłowy lub uszkodzony plik .tka.";
				}
				(new BAlert("Import .tka", info.String(), "OK"))->Go();
			}
			break;
		}
		case MSG_DEL_NOTEBOOK: {
			if (fCurrentNotebookId <= 0) {
				(new BAlert("Info", "Wybierz konkretny notatnik do usunięcia.", "OK"))->Go();
				break;
			}
			BAlert* confirm = new BAlert("Usuwanie notatnika",
				"Czy na pewno chcesz usunąć ten notatnik wraz ze wszystkimi jego notatkami?",
				"Anuluj", "Usuń wszystko", nullptr, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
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
			if (!fLoading && fCurrentNoteId >= 0) {
				SaveCurrentNote();
				int32 index = fNotesList->CurrentSelection();
				if (index >= 0) {
					auto* item = dynamic_cast<NoteItem*>(fNotesList->ItemAt(index));
					if (item != nullptr) {
						const char* title = fTitleEdit->Text();
						item->SetTitle((title && title[0]) ? title : "(Bez tytułu)");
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
			break;
		case MSG_REDO:
			fBodyEdit->PerformRedo();
			UpdateUndoRedoState();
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
				fImageOpenPanel->Window()->SetTitle("Wybierz plik obrazu");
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

	BAlert* confirm = new BAlert("Potwierdzenie",
		"Czy na pewno chcesz usunąć zaznaczoną notatkę?",
		"Anuluj", "Usuń", nullptr, B_WIDTH_AS_USUAL, B_WARNING_ALERT);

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

	fNotebooksList->AddItem(new NotebookItem(0, "Wszystkie notatki"));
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
		fNotesList->AddItem(new NoteItem(note.id, note.notebookId, note.title, note.snippet));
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
	}
}

void TankaWindow::SaveCurrentNote()
{
	if (fLoading || fCurrentNoteId < 0)
		return;

	fDb.UpdateNote(fCurrentNoteId, fTitleEdit->Text(), fBodyEdit->Text());
	UpdatePreview();
}
