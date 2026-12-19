#include "TankaWindow.h"
#include "AboutWindow.h"
#include "IconMenuItem.h"
#include "MarkdownEditorView.h"
#include "MarkdownRenderer.h"
#include "NoteItem.h"
#include "NotebookDialog.h"
#include "NotebookItem.h"
#include "VectorIcons.h"

#include <Alert.h>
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

enum {
	MSG_NEW_NOTE = 'newn',
	MSG_DEL_NOTE = 'deln',
	MSG_NEW_NOTEBOOK = 'nwnb',
	MSG_CREATE_NOTEBOOK = 'crnb',
	MSG_RENAME_NOTEBOOK = 'rnnb',
	MSG_UPDATE_NOTEBOOK = 'upnb',
	MSG_DEL_NOTEBOOK = 'dlnb',
	MSG_SELECT_NOTEBOOK = 'slnb',
	MSG_SELECT_NOTE = 'seln',
	MSG_SEARCH = 'srch',
	MSG_FOCUS_SEARCH = 'fsrc',
	MSG_CLEAR_SEARCH = 'csrc',
	MSG_CONTENT_CHANGED = 'cchg',
	MSG_MD_BOLD = 'mdbl',
	MSG_MD_ITALIC = 'mdit',
	MSG_MD_H1 = 'mdh1',
	MSG_MD_CODE = 'mdcd',
	MSG_MD_LIST = 'mdls',
	MSG_MD_QUOTE = 'mdqt',
	MSG_VIEW_SPLIT = 'vspl',
	MSG_VIEW_EDITOR = 'vedt',
	MSG_VIEW_PREVIEW = 'vprv',
	MSG_CYCLE_VIEW = 'vcyc',
	MSG_TOGGLE_NB = 'tgnb',
	MSG_TOGGLE_LIST = 'tgls',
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
	  fViewMode(VIEW_SPLIT)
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
	fileMenu->AddItem(new IconMenuItem("Usuń notatnik", new BMessage(MSG_DEL_NOTEBOOK),
		VectorIcons::Create(VICON_DELETE, 16)));
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new IconMenuItem("Zakończ", new BMessage(B_QUIT_REQUESTED),
		VectorIcons::Create(VICON_QUIT, 16), 'Q'));
	menuBar->AddItem(fileMenu);

	BMenu* editMenu = new BMenu("Edycja");
	editMenu->AddItem(new IconMenuItem("Szukaj w notatkach", new BMessage(MSG_FOCUS_SEARCH),
		VectorIcons::Create(VICON_SEARCH, 16), 'F'));
	editMenu->AddItem(new IconMenuItem("Wyczyść wyszukiwanie", new BMessage(MSG_CLEAR_SEARCH),
		VectorIcons::Create(VICON_CLEAR, 16)));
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
	toolBar->AddGlue();

	return toolBar;
}

BPrivate::BToolBar* TankaWindow::BuildFormatBar()
{
	BPrivate::BToolBar* formatBar = new BPrivate::BToolBar(B_HORIZONTAL);

	formatBar->AddAction(MSG_MD_BOLD, this, VectorIcons::Create(VICON_MD_BOLD, 20),
		"Pogrubienie (**tekst**)");
	formatBar->AddAction(MSG_MD_ITALIC, this, VectorIcons::Create(VICON_MD_ITALIC, 20),
		"Kursywa (*tekst*)");
	formatBar->AddAction(MSG_MD_H1, this, VectorIcons::Create(VICON_MD_H1, 20),
		"Nagłówek (# Tytuł)");
	formatBar->AddSeparator();
	formatBar->AddAction(MSG_MD_CODE, this, VectorIcons::Create(VICON_MD_CODE, 20),
		"Kod (`kod`)");
	formatBar->AddAction(MSG_MD_LIST, this, VectorIcons::Create(VICON_MD_LIST, 20),
		"Lista punktowana (- punkt)");
	formatBar->AddAction(MSG_MD_QUOTE, this, VectorIcons::Create(VICON_MD_QUOTE, 20),
		"Cytat (> tekst)");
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

	fNotebooksList = new BListView("notebooks_list", B_SINGLE_SELECTION_LIST, B_WILL_DRAW | B_NAVIGABLE | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE);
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

	BPrivate::BToolBar* formatBar = BuildFormatBar();

	fBodyEdit = new MarkdownEditorView("body", this, MSG_CONTENT_CHANGED);
	fBodyEdit->SetInsets(14, 12, 14, 12);
	fBodyScroll = new BScrollView("body_scroll", fBodyEdit, 0, false, true, B_NO_BORDER);

	fPreviewView = new BTextView("preview");
	fPreviewView->SetWordWrap(true);
	fPreviewView->MakeEditable(false);
	fPreviewView->SetStylable(true);
	fPreviewView->SetInsets(16, 12, 16, 12);
	fPreviewScroll = new BScrollView("preview_scroll", fPreviewView, 0, false, true, B_NO_BORDER);

	fEditorSplit = new BSplitView(B_HORIZONTAL, 1.0f);
	BLayoutBuilder::Split<>(fEditorSplit)
		.Add(fBodyScroll, fSettings.editorWeight0)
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
			.Add(formatBar)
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

	fBodyEdit->SetViewColor(editorBg);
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
			int64_t targetNb = (fCurrentNotebookId > 0) ? fCurrentNotebookId : 1;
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
			if (fCurrentNotebookId <= 1) {
				(new BAlert("Info", "Nie można zmienić nazwy domyślnego notatnika.", "OK"))->Go();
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
		case MSG_DEL_NOTEBOOK: {
			if (fCurrentNotebookId <= 1) {
				(new BAlert("Info", "Nie można usunąć domyślnego notatnika.", "OK"))->Go();
				break;
			}
			fDb.DeleteNotebook(fCurrentNotebookId);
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
		case MSG_MD_BOLD:
			WrapSelection("**", "**");
			break;
		case MSG_MD_ITALIC:
			WrapSelection("*", "*");
			break;
		case MSG_MD_H1:
			PrefixLine("# ");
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
		fNotesList->AddItem(new NoteItem(note.id, note.title, note.snippet));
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
	}
}

void TankaWindow::SaveCurrentNote()
{
	if (fLoading || fCurrentNoteId < 0)
		return;

	fDb.UpdateNote(fCurrentNoteId, fTitleEdit->Text(), fBodyEdit->Text());
	UpdatePreview();
}
