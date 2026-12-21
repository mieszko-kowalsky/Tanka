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
#include "TagItem.h"
#include "NotebookDialog.h"
#include "QuickSwitcherWindow.h"
#include "NotebookItem.h"
#include "VectorIcons.h"

#include <Alert.h>
#include <PrintJob.h>
#include <StatusBar.h>
#include <Button.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Catalog.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "TankaWindow"
#include <File.h>
#include <FilePanel.h>
#include <Directory.h>
#include <FindDirectory.h>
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
#include <sstream>
#include <algorithm>
#include <ctime>
#include <dirent.h>
#include <sys/stat.h>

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
	MSG_NEW_NOTE_MENU = 'nwnm',
	MSG_TPL_MEETING = 'tpl1',
	MSG_TPL_DAILY = 'tpl2',
	MSG_TPL_JOURNAL = 'tpl3',
	MSG_TPL_PROJECT = 'tpl4',
	MSG_DEL_NOTE = 'deln',
	MSG_RESTORE_NOTE = 'rsnt',
	MSG_EMPTY_TRASH = 'emtr',
	MSG_PIN_NOTE = 'pnnt',
	MSG_DUP_NOTE = 'dpnt',
	MSG_MOVE_NOTE = 'mvnt',
	MSG_EXPORT_SINGLE_NOTE = 'exsn',
	MSG_EXPORT_SINGLE_DONE = 'exsd',
	MSG_EXPORT_HTML = 'exht',
	MSG_EXPORT_HTML_DONE = 'exhd',
	MSG_EXPORT_PDF = 'expf',
	MSG_EXPORT_PDF_DONE = 'expd',
	MSG_PRINT_NOTE = 'prnt',
	MSG_SHOW_OUTLINE = 'outl',
	MSG_JUMP_OFFSET = 'jmpo',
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
	MSG_SELECT_TAG = 'sltg',
	MSG_SELECT_NOTE = 'seln',
	MSG_SEARCH = 'srch',
	MSG_FOCUS_SEARCH = 'fsrc',
	MSG_QUICK_SWITCHER = 'qksw',
	MSG_CLEAR_SEARCH = 'csrc',
	MSG_TOGGLE_FIND_BAR = 'tgfb',
	MSG_FIND_NEXT = 'fdnx',
	MSG_REPLACE_ONE = 'rpon',
	MSG_REPLACE_ALL = 'rpal',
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
	MSG_MD_WIKILINK = 'mdwl',
	MSG_OPEN_WIKILINK = 'opwl',
	MSG_OPEN_NOTE_ID = 'opni',
	MSG_TOGGLE_TASK = 'tgtc',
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
	MSG_SPELL_READY = 'sprd',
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

class PreviewTextView : public BTextView {
public:
	PreviewTextView(const char* name, BHandler* target, uint32 wikiMsg, uint32 taskMsg)
		: BTextView(name), fTarget(target), fWikiMsg(wikiMsg), fTaskMsg(taskMsg) {}

	std::vector<WikiLinkSpan>& Links() { return fLinks; }
	std::vector<TaskCheckboxSpan>& Tasks() { return fTasks; }

	void MouseDown(BPoint where) override
	{
		int32 offset = OffsetAt(where);
		if (offset >= 0 && fTarget != nullptr) {
			for (const auto& task : fTasks) {
				if (offset >= task.start && offset <= task.end) {
					BMessage tm(fTaskMsg);
					tm.AddInt32("line_index", task.bodyLineIndex);
					BMessenger(fTarget).SendMessage(&tm);
					return;
				}
			}
			for (const auto& link : fLinks) {
				if (offset >= link.start && offset <= link.end) {
					BPoint screenPt = where;
					ConvertToScreen(&screenPt);
					BMessage m(fWikiMsg);
					m.AddString("title", link.title.c_str());
					m.AddPoint("screen_pt", screenPt);
					BMessenger(fTarget).SendMessage(&m);
					return;
				}
			}
		}

		const char* txt = Text();
		int32 len = TextLength();
		if (txt != nullptr && offset >= 0 && offset < len) {
			std::string full(txt, len);
			int32 start = offset;
			while (start > 0 && txt[start - 1] != ' ' && txt[start - 1] != '\t'
				&& txt[start - 1] != '(' && txt[start - 1] != '\n') {
				--start;
			}
			int32 end = offset;
			while (end < len && txt[end] != ' ' && txt[end] != ')' && txt[end] != '\n') {
				++end;
			}
			std::string token = full.substr(start, end - start);
			if (token.rfind("http://", 0) == 0 || token.rfind("https://", 0) == 0) {
				const char* args[] = { token.c_str(), nullptr };
				be_roster->Launch("text/html", 1, const_cast<char**>(args));
				return;
			}
		}
		BTextView::MouseDown(where);
	}

private:
	BHandler* fTarget;
	uint32 fWikiMsg;
	uint32 fTaskMsg;
	std::vector<WikiLinkSpan> fLinks;
	std::vector<TaskCheckboxSpan> fTasks;
};

class ClearIconButton : public BView {
public:
	ClearIconButton(BTextControl* owner, uint32 clearWhat)
		: BView(BRect(0, 0, 17, 17), "clear_icon", B_FOLLOW_RIGHT | B_FOLLOW_V_CENTER, B_WILL_DRAW),
		  fOwner(owner), fClearWhat(clearWhat)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	void Draw(BRect updateRect) override
	{
		BRect b = Bounds();
		BPoint c((b.left + b.right) * 0.5f, (b.top + b.bottom) * 0.5f);
		SetFlags(Flags() | B_SUBPIXEL_PRECISE);
		SetHighColor(make_color(220, 53, 69));
		FillEllipse(c, 7.0f, 7.0f);
		SetHighColor(make_color(255, 255, 255));
		SetPenSize(1.4f);
		StrokeLine(BPoint(c.x - 2.8f, c.y - 2.8f), BPoint(c.x + 2.8f, c.y + 2.8f));
		StrokeLine(BPoint(c.x + 2.8f, c.y - 2.8f), BPoint(c.x - 2.8f, c.y + 2.8f));
	}

	void MouseDown(BPoint where) override
	{
		if (fOwner != nullptr) {
			fOwner->SetText("");
			Hide();
			if (Window() != nullptr)
				Window()->PostMessage(fClearWhat);
		}
	}

private:
	BTextControl* fOwner;
	uint32 fClearWhat;
};

class ClearableSearchControl : public BTextControl {
public:
	ClearableSearchControl(const char* name, const char* label, BMessage* msg, uint32 clearWhat)
		: BTextControl(name, label, "", msg)
	{
		fClearBtn = new ClearIconButton(this, clearWhat);
		fClearBtn->Hide();
		TextView()->AddChild(fClearBtn);
	}

	void AttachedToWindow() override
	{
		BTextControl::AttachedToWindow();
		RepositionClearBtn();
	}

	void FrameResized(float w, float h) override
	{
		BTextControl::FrameResized(w, h);
		RepositionClearBtn();
	}

	void UpdateClearVisibility()
	{
		RepositionClearBtn();
		const char* txt = Text();
		bool hasText = (txt != nullptr && txt[0] != '\0');
		if (hasText && fClearBtn->IsHidden())
			fClearBtn->Show();
		else if (!hasText && !fClearBtn->IsHidden())
			fClearBtn->Hide();
	}

private:
	void RepositionClearBtn()
	{
		BRect tvBounds = TextView()->Bounds();
		float y = (tvBounds.Height() - 17.0f) * 0.5f;
		if (y < 0.0f) y = 0.0f;
		fClearBtn->MoveTo(tvBounds.right - 20.0f, y);
	}

	ClearIconButton* fClearBtn;
};

TankaWindow::TankaWindow()
	: BWindow(BRect(50, 50, 1380, 840), "Tanka", B_TITLED_WINDOW, B_QUIT_ON_WINDOW_CLOSE),
	  fCurrentNotebookId(0),
	  fCurrentNoteId(-1),
	  fLoading(false),
	  fViewMode(VIEW_SPLIT),
	  fFormatBar(nullptr),
	  fFindBar(nullptr),
	  fFindInput(nullptr),
	  fReplaceInput(nullptr),
	  fUndoMenuItem(nullptr),
	  fRedoMenuItem(nullptr),
	  fExportPanel(nullptr),
	  fTkaSavePanel(nullptr),
	  fTkaOpenPanel(nullptr),
	  fImageOpenPanel(nullptr),
	  fSingleNoteExportPanel(nullptr),
	  fHtmlExportPanel(nullptr),
	  fPdfExportPanel(nullptr)
{
	SettingsManager::Load(fSettings);
	MoveTo(fSettings.windowFrame.LeftTop());
	ResizeTo(fSettings.windowFrame.Width(), fSettings.windowFrame.Height());

	fDb.Open();
	BuildLayout();
	fBodyEdit->SetSpellChecker(&fSpellChecker);
	fSpellChecker.InitAsync(fSettings.language, BMessenger(this), MSG_SPELL_READY);
	fBodyEdit->SetSpellCheckEnabled(fSettings.spellCheck);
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
	delete fHtmlExportPanel;
	delete fPdfExportPanel;
	fSettings.windowFrame = Frame();
	fSettings.colWeight0 = fMainSplit->ItemWeight(0);
	fSettings.colWeight1 = fMainSplit->ItemWeight(1);
	fSettings.colWeight2 = fMainSplit->ItemWeight(2);
	fSettings.editorWeight0 = fEditorSplit->ItemWeight(0);
	fSettings.editorWeight1 = fEditorSplit->ItemWeight(1);
	fSettings.viewMode = static_cast<int32>(fViewMode);
	fSettings.spellCheck = fBodyEdit->IsSpellCheckEnabled();
	SettingsManager::Save(fSettings);
}

bool TankaWindow::QuitRequested()
{
	SaveCurrentNote();
	fSettings.windowFrame = Frame();
	fSettings.colWeight0 = fMainSplit->ItemWeight(0);
	fSettings.colWeight1 = fMainSplit->ItemWeight(1);
	fSettings.colWeight2 = fMainSplit->ItemWeight(2);
	fSettings.editorWeight0 = fEditorSplit->ItemWeight(0);
	fSettings.editorWeight1 = fEditorSplit->ItemWeight(1);
	fSettings.viewMode = static_cast<int32>(fViewMode);
	fSettings.spellCheck = fBodyEdit->IsSpellCheckEnabled();
	SettingsManager::Save(fSettings);

	if (fSettings.autoBackup) {
		BPath settingsPath;
		if (find_directory(B_USER_SETTINGS_DIRECTORY, &settingsPath) == B_OK) {
			settingsPath.Append("Tanka");
			std::string baseDir = settingsPath.Path();
			std::string dbPath = baseDir + "/tanka.db";
			std::string bkpDir = baseDir + "/backups";
			create_directory(bkpDir.c_str(), 0755);

			time_t now = time(nullptr);
			struct tm tmInfo;
			localtime_r(&now, &tmInfo);
			char stamp[40];
			strftime(stamp, sizeof(stamp), "tanka_%Y-%m-%d_%H-%M-%S.db", &tmInfo);
			std::string dstPath = bkpDir + "/" + stamp;

			FILE* src = fopen(dbPath.c_str(), "rb");
			if (src != nullptr) {
				FILE* dst = fopen(dstPath.c_str(), "wb");
				if (dst != nullptr) {
					char buf[16384];
					size_t n = 0;
					while ((n = fread(buf, 1, sizeof(buf), src)) > 0)
						fwrite(buf, 1, n, dst);
					fclose(dst);
				}
				fclose(src);
			}

			DIR* dir = opendir(bkpDir.c_str());
			if (dir != nullptr) {
				std::vector<std::string> files;
				struct dirent* ent = nullptr;
				while ((ent = readdir(dir)) != nullptr) {
					std::string fn(ent->d_name);
					if (fn.rfind("tanka_", 0) == 0 && fn.size() > 3 && fn.substr(fn.size() - 3) == ".db")
						files.push_back(bkpDir + "/" + fn);
				}
				closedir(dir);
				std::sort(files.begin(), files.end());
				while (files.size() > 5) {
					remove(files.front().c_str());
					files.erase(files.begin());
				}
			}
		}
	}

	return BWindow::QuitRequested();
}

BMenuBar* TankaWindow::BuildMenuBar()
{
	BMenuBar* menuBar = new BMenuBar("menubar");

	BMenu* fileMenu = new BMenu(B_TRANSLATE("File"));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("New note"), new BMessage(MSG_NEW_NOTE),
		VectorIcons::Create(VICON_NEW_NOTE, 16), 'N'));
	BMenu* tplMenu = new BMenu(B_TRANSLATE("New from template"));
	tplMenu->AddItem(new IconMenuItem(B_TRANSLATE("Meeting notes"), new BMessage(MSG_TPL_MEETING),
		VectorIcons::Create(VICON_NEW_NOTE, 16)));
	tplMenu->AddItem(new IconMenuItem(B_TRANSLATE("Daily plan & tasks"), new BMessage(MSG_TPL_DAILY),
		VectorIcons::Create(VICON_MD_TASK, 16)));
	tplMenu->AddItem(new IconMenuItem(B_TRANSLATE("Journal entry"), new BMessage(MSG_TPL_JOURNAL),
		VectorIcons::Create(VICON_NEW_NOTE, 16)));
	tplMenu->AddItem(new IconMenuItem(B_TRANSLATE("Project specification"), new BMessage(MSG_TPL_PROJECT),
		VectorIcons::Create(VICON_OUTLINE, 16)));
	fileMenu->AddItem(new IconMenuItem(tplMenu, VectorIcons::Create(VICON_NEW_NOTE, 16)));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("New notebook…"), new BMessage(MSG_NEW_NOTEBOOK),
		VectorIcons::Create(VICON_NEW_NOTEBOOK, 16), 'B'));
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Delete note"), new BMessage(MSG_DEL_NOTE),
		VectorIcons::Create(VICON_DELETE, 16), 'D'));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Rename notebook…"), new BMessage(MSG_RENAME_NOTEBOOK),
		VectorIcons::Create(VICON_NEW_NOTEBOOK, 16), 'R'));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Export note to HTML…"), new BMessage(MSG_EXPORT_HTML),
		VectorIcons::Create(VICON_EXPORT, 16)));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Export note to PDF…"), new BMessage(MSG_EXPORT_PDF),
		VectorIcons::Create(VICON_EXPORT, 16)));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Export notebook to .md…"), new BMessage(MSG_EXPORT_NOTEBOOK),
		VectorIcons::Create(VICON_EXPORT, 16), 'E'));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Export archive (.tka)…"), new BMessage(MSG_EXPORT_TKA),
		VectorIcons::Create(VICON_EXPORT, 16), 'S'));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Import archive (.tka)…"), new BMessage(MSG_IMPORT_TKA),
		VectorIcons::Create(VICON_IMPORT, 16), 'O'));
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Delete notebook"), new BMessage(MSG_DEL_NOTEBOOK),
		VectorIcons::Create(VICON_DELETE, 16)));
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new IconMenuItem(B_TRANSLATE("Print…"), new BMessage(MSG_PRINT_NOTE),
		VectorIcons::Create(VICON_PRINT, 16), 'P'));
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
	editMenu->AddItem(new IconMenuItem(B_TRANSLATE("Quick switcher…"), new BMessage(MSG_QUICK_SWITCHER),
		VectorIcons::Create(VICON_SEARCH, 16), 'K'));
	editMenu->AddItem(new IconMenuItem(B_TRANSLATE("Search notes"), new BMessage(MSG_FOCUS_SEARCH),
		VectorIcons::Create(VICON_SEARCH, 16), 'F'));
	editMenu->AddItem(new IconMenuItem(B_TRANSLATE("Clear search"), new BMessage(MSG_CLEAR_SEARCH),
		VectorIcons::Create(VICON_CLEAR, 16)));
	editMenu->AddItem(new IconMenuItem(B_TRANSLATE("Find & Replace in note…"), new BMessage(MSG_TOGGLE_FIND_BAR),
		VectorIcons::Create(VICON_SEARCH, 16), 'H'));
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
	toolBar->AddAction(MSG_NEW_NOTE_MENU, this, VectorIcons::Create(VICON_DROPDOWN, 16),
		B_TRANSLATE("New note from template"));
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
	formatBar->AddAction(MSG_MD_WIKILINK, this, VectorIcons::Create(VICON_MD_WIKILINK, 20),
		B_TRANSLATE("Note link ([[Note title]])"));
	formatBar->AddAction(MSG_MD_LINK, this, VectorIcons::Create(VICON_MD_LINK, 20),
		B_TRANSLATE("Link ([label](https://...))"));
	formatBar->AddAction(MSG_MD_IMAGE, this, VectorIcons::Create(VICON_MD_IMAGE, 20),
		B_TRANSLATE("Insert image (![alt](path))"));
	formatBar->AddAction(MSG_MD_HR, this, VectorIcons::Create(VICON_MD_HR, 20),
		B_TRANSLATE("Horizontal rule (---)"));
	formatBar->AddSeparator();
	formatBar->AddAction(MSG_SHOW_OUTLINE, this, VectorIcons::Create(VICON_OUTLINE, 20),
		B_TRANSLATE("Document outline (headings)"));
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

	fNotebooksList = new NotebooksListView("notebooks_list", MSG_RENAME_NOTEBOOK, MSG_EXPORT_NOTEBOOK, MSG_EXPORT_TKA, MSG_DEL_NOTEBOOK, MSG_MOVE_NOTE, MSG_EMPTY_TRASH);
	fNotebooksList->SetSelectionMessage(new BMessage(MSG_SELECT_NOTEBOOK));
	fNotebooksList->SetInvocationMessage(new BMessage(MSG_RENAME_NOTEBOOK));
	BScrollView* nbScroll = new BScrollView("nb_scroll", fNotebooksList, 0, false, true, B_NO_BORDER);
	nbScroll->SetExplicitMinSize(BSize(155, 100));

	BStringView* tagsHeader = new BStringView("tags_hdr", B_TRANSLATE("  TAGS"));
	tagsHeader->SetFont(&hdrFont);
	fTagsList = new BListView("tags_list", B_SINGLE_SELECTION_LIST, B_WILL_DRAW | B_NAVIGABLE);
	fTagsList->SetSelectionMessage(new BMessage(MSG_SELECT_TAG));
	BScrollView* tagsScroll = new BScrollView("tags_scroll", fTagsList, 0, false, true, B_NO_BORDER);
	tagsScroll->SetExplicitMinSize(BSize(155, 70));

	// Kolumna 2: Wyszukiwarka i karty notatek
	fSearchBox = new ClearableSearchControl("search", B_TRANSLATE("Search:"), new BMessage(MSG_SEARCH), MSG_CLEAR_SEARCH);
	fSearchBox->SetModificationMessage(new BMessage(MSG_SEARCH));
	fSearchBox->TextView()->SetInsets(2, 2, 22, 2);

	fNotesList = new NotesListView("notes_list", fDb, MSG_PIN_NOTE, MSG_DUP_NOTE, MSG_MOVE_NOTE, MSG_EXPORT_SINGLE_NOTE, MSG_EXPORT_HTML, MSG_EXPORT_PDF, MSG_DEL_NOTE, MSG_RESTORE_NOTE);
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

	fFindInput = new BTextControl("find_in", B_TRANSLATE("Find:"), "", new BMessage(MSG_FIND_NEXT));
	fReplaceInput = new BTextControl("repl_in", B_TRANSLATE("Replace:"), "", new BMessage(MSG_REPLACE_ONE));
	fFindInput->SetTarget(this);
	fReplaceInput->SetTarget(this);
	fFindInput->TextView()->SetFlags(fFindInput->TextView()->Flags() | B_NAVIGABLE);
	fReplaceInput->TextView()->SetFlags(fReplaceInput->TextView()->Flags() | B_NAVIGABLE);
	BButton* findNextBtn = new BButton("find_next", B_TRANSLATE("Next"), new BMessage(MSG_FIND_NEXT));
	BButton* replOneBtn = new BButton("repl_one", B_TRANSLATE("Replace"), new BMessage(MSG_REPLACE_ONE));
	BButton* replAllBtn = new BButton("repl_all", B_TRANSLATE("Replace all"), new BMessage(MSG_REPLACE_ALL));
	BButton* closeFindBtn = new BButton("close_find", "×", new BMessage(MSG_TOGGLE_FIND_BAR));
	findNextBtn->SetFlags(findNextBtn->Flags() | B_NAVIGABLE);
	replOneBtn->SetFlags(replOneBtn->Flags() | B_NAVIGABLE);
	replAllBtn->SetFlags(replAllBtn->Flags() | B_NAVIGABLE);
	closeFindBtn->SetFlags(closeFindBtn->Flags() | B_NAVIGABLE);
	closeFindBtn->SetExplicitMaxSize(BSize(28, 24));

	fFindBar = new BView("find_bar", B_WILL_DRAW);
	BLayoutBuilder::Group<>(fFindBar, B_HORIZONTAL, 6)
		.SetInsets(8, 4, 8, 4)
		.Add(fFindInput, 1.0f)
		.Add(findNextBtn)
		.Add(fReplaceInput, 1.0f)
		.Add(replOneBtn)
		.Add(replAllBtn)
		.Add(closeFindBtn);
	fFindBar->Hide();

	fBodyEdit = new MarkdownEditorView("body", this, MSG_CONTENT_CHANGED);
	fBodyEdit->SetInsets(10, 12, 14, 12);
	fLineNumbers = new LineNumberView(fBodyEdit);
	fBodyEdit->SetGutterView(fLineNumbers);
	fBodyScroll = new BScrollView("body_scroll", fBodyEdit, 0, false, true, B_NO_BORDER);

	fPreviewView = new PreviewTextView("preview", this, MSG_OPEN_WIKILINK, MSG_TOGGLE_TASK);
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
			.Add(nbScroll, 0.65f)
			.Add(new BSeparatorView(B_HORIZONTAL))
			.Add(tagsHeader)
			.Add(tagsScroll, 0.35f)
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
			.Add(fFindBar)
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
	fTagsList->SetViewColor(sidebarBg);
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

	std::string curTitle = fTitleEdit->Text();
	std::string fullMd = "# ";
	fullMd += curTitle;
	fullMd += "\n---\n";
	fullMd += fBodyEdit->Text();

	if (fCurrentNoteId >= 0 && !curTitle.empty()) {
		auto backlinks = fDb.FindBacklinks(fCurrentNoteId, curTitle);
		if (!backlinks.empty()) {
			fullMd += "\n\n---\n### ";
			fullMd += B_TRANSLATE("Backlinks");
			fullMd += "\n";
			for (const auto& bl : backlinks) {
				fullMd += "- [[" + bl.title + "]]\n";
			}
		}
	}

	auto* pv = dynamic_cast<PreviewTextView*>(fPreviewView);
	MarkdownRenderer::RenderToTextView(fullMd, fPreviewView, pv ? &pv->Links() : nullptr, pv ? &pv->Tasks() : nullptr);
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

void TankaWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	if (message->what == B_KEY_DOWN && fFindBar != nullptr && !fFindBar->IsHidden()) {
		int8 key = 0;
		if (message->FindInt8("byte", &key) == B_OK && key == B_ESCAPE) {
			PostMessage(MSG_TOGGLE_FIND_BAR);
			return;
		}
	}
	BWindow::DispatchMessage(message, handler);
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
		case MSG_NEW_NOTE_MENU: {
			BPopUpMenu* tplMenu = new BPopUpMenu("tb_tpl_menu", false, false);
			tplMenu->AddItem(new IconMenuItem(B_TRANSLATE("Meeting notes"), new BMessage(MSG_TPL_MEETING),
				VectorIcons::Create(VICON_NEW_NOTE, 16)));
			tplMenu->AddItem(new IconMenuItem(B_TRANSLATE("Daily plan & tasks"), new BMessage(MSG_TPL_DAILY),
				VectorIcons::Create(VICON_MD_TASK, 16)));
			tplMenu->AddItem(new IconMenuItem(B_TRANSLATE("Journal entry"), new BMessage(MSG_TPL_JOURNAL),
				VectorIcons::Create(VICON_NEW_NOTE, 16)));
			tplMenu->AddItem(new IconMenuItem(B_TRANSLATE("Project specification"), new BMessage(MSG_TPL_PROJECT),
				VectorIcons::Create(VICON_OUTLINE, 16)));
			tplMenu->SetTargetForItems(this);

			BPoint pt = fToolBar->ConvertToScreen(BPoint(76, fToolBar->Bounds().bottom));
			BView* btn = fToolBar->FindView("nwnm");
			if (btn != nullptr)
				pt = btn->ConvertToScreen(BPoint(0, btn->Bounds().bottom));
			tplMenu->Go(pt, true, true, true);
			break;
		}
		case MSG_QUICK_SWITCHER: {
			SaveCurrentNote();
			(new QuickSwitcherWindow(fDb, BMessenger(this), MSG_OPEN_NOTE_ID))->Show();
			break;
		}
		case MSG_TPL_MEETING:
		case MSG_TPL_DAILY:
		case MSG_TPL_JOURNAL:
		case MSG_TPL_PROJECT: {
			SaveCurrentNote();
			int64_t targetNb = fCurrentNotebookId;
			if (targetNb <= 0) {
				auto nbs = fDb.GetNotebooks();
				targetNb = nbs.empty() ? fDb.CreateNotebook(B_TRANSLATE("General")) : nbs[0].id;
				if (nbs.empty()) ReloadNotebooks(0);
			}
			time_t now = time(nullptr);
			struct tm tmInfo;
			localtime_r(&now, &tmInfo);
			char dateBuf[32];
			strftime(dateBuf, sizeof(dateBuf), "%Y-%m-%d", &tmInfo);

			BString title, body;
			if (msg->what == MSG_TPL_MEETING) {
				title.SetToFormat(B_TRANSLATE("Meeting — %s"), dateBuf);
				body = B_TRANSLATE("## Participants\n- \n\n## Agenda\n1. \n\n## Decisions & Action Items\n- [ ] \n");
			} else if (msg->what == MSG_TPL_DAILY) {
				title.SetToFormat(B_TRANSLATE("Daily plan — %s"), dateBuf);
				body = B_TRANSLATE("## Top Priorities\n- [ ] \n- [ ] \n\n## Tasks\n- [ ] \n\n## Notes\n\n");
			} else if (msg->what == MSG_TPL_JOURNAL) {
				title.SetToFormat(B_TRANSLATE("Journal — %s"), dateBuf);
				body = B_TRANSLATE("## Highlights of the day\n- \n\n## Thoughts & Reflections\n\n");
			} else {
				title.SetToFormat(B_TRANSLATE("Project — %s"), dateBuf);
				body = B_TRANSLATE("## Goal\n\n## Milestones\n- [ ] Phase 1\n- [ ] Phase 2\n\n## Technical Notes\n```\n\n```\n");
			}
			fDb.CreateNote(targetNb, title.String(), body.String());
			ReloadNotes(fSearchBox->Text());
			if (fNotesList->CountItems() > 0)
				fNotesList->Select(0);
			fTitleEdit->MakeFocus(true);
			fTitleEdit->SelectAll();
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
		case MSG_EXPORT_HTML: {
			SaveCurrentNote();
			int64_t reqId = fCurrentNoteId;
			msg->FindInt64("note_id", &reqId);
			NoteData nd;
			if (reqId < 0 || !fDb.GetNote(reqId, nd))
				break;
			delete fHtmlExportPanel; fHtmlExportPanel = nullptr;
			fHtmlExportPanel = new BFilePanel(B_SAVE_PANEL, new BMessenger(this),
				nullptr, 0, false, new BMessage(MSG_EXPORT_HTML_DONE));
			if (fHtmlExportPanel->Window()->Lock()) {
				fHtmlExportPanel->Window()->SetTitle(B_TRANSLATE("Export note to HTML"));
				fHtmlExportPanel->Window()->Unlock();
			}
			BString defaultName(nd.title.c_str());
			defaultName.Trim();
			if (defaultName.IsEmpty()) defaultName = "note";
			defaultName.ReplaceAll("/", "_");
			defaultName << ".html";
			BMessage* doneMsg = new BMessage(MSG_EXPORT_HTML_DONE);
			doneMsg->AddInt64("note_id", reqId);
			fHtmlExportPanel->SetMessage(doneMsg);
			delete doneMsg;
			fHtmlExportPanel->SetSaveText(defaultName.String());
			fHtmlExportPanel->Show();
			break;
		}
		case MSG_EXPORT_HTML_DONE: {
			delete fHtmlExportPanel; fHtmlExportPanel = nullptr;
			UpdateIfNeeded();
			int64_t exportId = fCurrentNoteId;
			msg->FindInt64("note_id", &exportId);
			entry_ref dirRef;
			const char* name = nullptr;
			if (exportId >= 0 && msg->FindRef("directory", &dirRef) == B_OK
				&& msg->FindString("name", &name) == B_OK) {
				if (ExportManager::ExportNoteToHtml(fDb, exportId, dirRef, name)) {
					(new BAlert(B_TRANSLATE("Export complete"),
						B_TRANSLATE("Note exported to HTML."),
						B_TRANSLATE("OK")))->Go();
				}
			}
			break;
		}
		case MSG_EXPORT_PDF: {
			SaveCurrentNote();
			int64_t reqId = fCurrentNoteId;
			msg->FindInt64("note_id", &reqId);
			NoteData nd;
			if (reqId < 0 || !fDb.GetNote(reqId, nd))
				break;
			delete fPdfExportPanel; fPdfExportPanel = nullptr;
			fPdfExportPanel = new BFilePanel(B_SAVE_PANEL, new BMessenger(this),
				nullptr, 0, false, new BMessage(MSG_EXPORT_PDF_DONE));
			if (fPdfExportPanel->Window()->Lock()) {
				fPdfExportPanel->Window()->SetTitle(B_TRANSLATE("Export note to PDF"));
				fPdfExportPanel->Window()->Unlock();
			}
			BString defaultName(nd.title.c_str());
			defaultName.Trim();
			if (defaultName.IsEmpty()) defaultName = "note";
			defaultName.ReplaceAll("/", "_");
			defaultName << ".pdf";
			BMessage* doneMsg = new BMessage(MSG_EXPORT_PDF_DONE);
			doneMsg->AddInt64("note_id", reqId);
			fPdfExportPanel->SetMessage(doneMsg);
			delete doneMsg;
			fPdfExportPanel->SetSaveText(defaultName.String());
			fPdfExportPanel->Show();
			break;
		}
		case MSG_EXPORT_PDF_DONE: {
			delete fPdfExportPanel; fPdfExportPanel = nullptr;
			UpdateIfNeeded();
			int64_t exportId = fCurrentNoteId;
			msg->FindInt64("note_id", &exportId);
			entry_ref dirRef;
			const char* name = nullptr;
			if (exportId >= 0 && msg->FindRef("directory", &dirRef) == B_OK
				&& msg->FindString("name", &name) == B_OK) {
				if (ExportManager::ExportNoteToPdf(fDb, exportId, dirRef, name)) {
					(new BAlert(B_TRANSLATE("Export complete"),
						B_TRANSLATE("Note exported to PDF."),
						B_TRANSLATE("OK")))->Go();
				}
			}
			break;
		}
		case MSG_PRINT_NOTE: {
			if (fCurrentNoteId < 0)
				break;
			SaveCurrentNote();

			BPrintJob job(fTitleEdit->Text());
			if (job.ConfigPage() != B_OK)
				break;
			BMessage* settings = job.Settings();
			if (settings != nullptr)
				job.SetSettings(settings);
			if (job.ConfigJob() != B_OK)
				break;

			BRect pageRect = job.PrintableRect();
			float pageW = pageRect.Width() > 50.0f ? pageRect.Width() : 500.0f;
			float pageH = pageRect.Height() > 50.0f ? pageRect.Height() : 720.0f;

			// Dedykowany widok drukowania z pełną obsługą UTF-8 i czystym łamaniem wierszy
			struct PrintLine {
				std::string text;
				float size;
				bool bold;
				bool isRule;
			};

			BFont baseFont;
			if (baseFont.SetFamilyAndStyle("Noto Sans", "Regular") != B_OK)
				baseFont.SetFamilyAndStyle("DejaVu Sans", "Book");
			baseFont.SetEncoding(B_UNICODE_UTF8);

			std::vector<PrintLine> lines;
			lines.push_back({ fTitleEdit->Text(), 17.0f, true, false });
			lines.push_back({ "", 10.0f, false, true });

			auto wrapAndPush = [&](const std::string& raw, float sz, bool isBold) {
				if (raw.empty()) {
					lines.push_back({ "", sz, isBold, false });
					return;
				}
				BFont f(baseFont);
				f.SetSize(sz);
				if (isBold) f.SetFace(B_BOLD_FACE);

				std::string cur;
				size_t i = 0;
				while (i < raw.size()) {
					size_t nextSp = raw.find(' ', i);
					std::string token = (nextSp == std::string::npos) ? raw.substr(i) : raw.substr(i, nextSp - i + 1);
					std::string cand = cur + token;
					if (!cur.empty() && f.StringWidth(cand.c_str()) > pageW - 16.0f) {
						lines.push_back({ cur, sz, isBold, false });
						cur = token;
					} else {
						cur = cand;
					}
					if (nextSp == std::string::npos) break;
					i = nextSp + 1;
				}
				if (!cur.empty())
					lines.push_back({ cur, sz, isBold, false });
			};

			std::istringstream stream(fBodyEdit->Text());
			std::string rawLine;
			while (std::getline(stream, rawLine)) {
				if (!rawLine.empty() && rawLine.back() == 13) rawLine.pop_back();
				if (rawLine == "---" || rawLine == "***") {
					lines.push_back({ "", 10.0f, false, true });
				} else if (rawLine.rfind("### ", 0) == 0) {
					wrapAndPush(rawLine.substr(4), 12.5f, true);
				} else if (rawLine.rfind("## ", 0) == 0) {
					wrapAndPush(rawLine.substr(3), 14.0f, true);
				} else if (rawLine.rfind("# ", 0) == 0) {
					wrapAndPush(rawLine.substr(2), 15.5f, true);
				} else if (rawLine.rfind("- [ ] ", 0) == 0) {
					wrapAndPush("[ ] " + rawLine.substr(6), 10.5f, false);
				} else if (rawLine.rfind("- [x] ", 0) == 0 || rawLine.rfind("- [X] ", 0) == 0) {
					wrapAndPush("[x] " + rawLine.substr(6), 10.5f, false);
				} else {
					wrapAndPush(rawLine, 10.5f, false);
				}
			}

			class SheetPrintView : public BView {
			public:
				SheetPrintView(BRect r, const BFont& bf, const std::vector<PrintLine>& lns, float pH)
					: BView(r, "sheet_print", B_FOLLOW_NONE, B_WILL_DRAW),
					  fBase(bf), fLines(lns), fPageH(pH)
				{
					SetViewColor(255, 255, 255);
				}
				void Draw(BRect updateRect) override
				{
					SetHighColor(255, 255, 255);
					FillRect(updateRect);
					float y = 16.0f;
					for (const auto& ln : fLines) {
						BFont f(fBase);
						f.SetSize(ln.size);
						if (ln.bold) f.SetFace(B_BOLD_FACE);
						font_height fh;
						f.GetHeight(&fh);
						float step = fh.ascent + fh.descent + fh.leading + 4.0f;
						// Nie przecinamy wiersza na granicy strony
						int32 pageStart = static_cast<int32>(y / fPageH);
						int32 pageEnd = static_cast<int32>((y + step) / fPageH);
						if (pageEnd > pageStart)
							y = pageEnd * fPageH + 16.0f;

						if (y + step >= updateRect.top && y <= updateRect.bottom) {
							if (ln.isRule) {
								SetHighColor(180, 180, 180);
								StrokeLine(BPoint(4.0f, y + step * 0.4f), BPoint(Bounds().right - 8.0f, y + step * 0.4f));
							} else if (!ln.text.empty()) {
								SetFont(&f);
								SetHighColor(0, 0, 0);
								DrawString(ln.text.c_str(), BPoint(4.0f, y + fh.ascent));
							}
						}
						y += step;
					}
				}
				float TotalHeight() const
				{
					float y = 16.0f;
					for (const auto& ln : fLines) {
						BFont f(fBase);
						f.SetSize(ln.size);
						font_height fh;
						f.GetHeight(&fh);
						float step = fh.ascent + fh.descent + fh.leading + 4.0f;
						int32 pageStart = static_cast<int32>(y / fPageH);
						int32 pageEnd = static_cast<int32>((y + step) / fPageH);
						if (pageEnd > pageStart)
							y = pageEnd * fPageH + 16.0f;
						y += step;
					}
					return y + 16.0f;
				}
			private:
				BFont fBase;
				std::vector<PrintLine> fLines;
				float fPageH;
			};

			SheetPrintView* sheet = new SheetPrintView(BRect(0, 0, pageW, pageH), baseFont, lines, pageH);
			float totalH = sheet->TotalHeight();
			sheet->ResizeTo(pageW, totalH > pageH ? totalH : pageH);

			BWindow* tmpWin = new BWindow(BRect(-2000, -2000, -2000 + pageW, -2000 + pageH),
				"print_host", B_NO_BORDER_WINDOW_LOOK, B_NORMAL_WINDOW_FEEL, 0);
			tmpWin->AddChild(sheet);
			tmpWin->Show();
			tmpWin->Lock();

			int32 maxPages = static_cast<int32>((totalH - 1.0f) / pageH) + 1;
			int32 firstPage = job.FirstPage();
			int32 lastPage = job.LastPage();
			if (firstPage < 1) firstPage = 1;
			if (lastPage > maxPages || lastPage < firstPage) lastPage = maxPages;

			job.BeginJob();
			for (int32 p = firstPage; p <= lastPage; ++p) {
				BRect srcRect(0, (p - 1) * pageH, pageW, p * pageH);
				job.DrawView(sheet, srcRect, B_ORIGIN);
				job.SpoolPage();
				if (!job.CanContinue())
					break;
			}
			job.CommitJob();
			tmpWin->Quit();
			break;
		}
		case MSG_SHOW_OUTLINE: {
			const char* buf = fBodyEdit->Text();
			int32 len = fBodyEdit->TextLength();
			BPopUpMenu* menu = new BPopUpMenu("outline_menu", false, false);
			int32 pos = 0;
			int32 count = 0;
			while (pos < len) {
				int32 lineEnd = pos;
				while (lineEnd < len && buf[lineEnd] != '\n') ++lineEnd;
				int32 lineLen = lineEnd - pos;
				int level = 0;
				int32 textOff = 0;
				if (lineLen > 4 && strncmp(buf + pos, "### ", 4) == 0) { level = 3; textOff = 4; }
				else if (lineLen > 3 && strncmp(buf + pos, "## ", 3) == 0) { level = 2; textOff = 3; }
				else if (lineLen > 2 && strncmp(buf + pos, "# ", 2) == 0) { level = 1; textOff = 2; }

				if (level > 0) {
					BString title;
					for (int i = 1; i < level; ++i) title << "    ";
					title.Append(buf + pos + textOff, lineLen - textOff);
					BMessage* jmp = new BMessage(MSG_JUMP_OFFSET);
					jmp->AddInt32("offset", pos);
					menu->AddItem(new IconMenuItem(title.String(), jmp,
						VectorIcons::Create(VICON_OUTLINE, 16)));
					++count;
				}
				pos = lineEnd + 1;
			}
			if (count == 0) {
				BMenuItem* empty = new BMenuItem(B_TRANSLATE("(No headings in note)"), nullptr);
				empty->SetEnabled(false);
				menu->AddItem(empty);
			}
			menu->SetTargetForItems(this);
			BPoint pt = fFormatBar->ConvertToScreen(BPoint(fFormatBar->Bounds().right - 140, fFormatBar->Bounds().bottom));
			menu->Go(pt, true, true, true);
			break;
		}
		case MSG_JUMP_OFFSET: {
			int32 off = 0;
			if (msg->FindInt32("offset", &off) == B_OK) {
				fBodyEdit->Select(off, off);
				fBodyEdit->ScrollToOffset(off);
				fBodyEdit->MakeFocus(true);
			}
			break;
		}
		case MSG_EXPORT_SINGLE_NOTE: {
			SaveCurrentNote();
			int64_t reqId = fCurrentNoteId;
			msg->FindInt64("note_id", &reqId);
			NoteData nd;
			if (reqId < 0 || !fDb.GetNote(reqId, nd))
				break;
			delete fSingleNoteExportPanel; fSingleNoteExportPanel = nullptr;
			fSingleNoteExportPanel = new BFilePanel(B_SAVE_PANEL, new BMessenger(this),
				nullptr, 0, false, new BMessage(MSG_EXPORT_SINGLE_DONE));
			if (fSingleNoteExportPanel->Window()->Lock()) {
				fSingleNoteExportPanel->Window()->SetTitle(B_TRANSLATE("Export note to Markdown (.md)"));
				fSingleNoteExportPanel->Window()->Unlock();
			}
			BString defaultName(nd.title.c_str());
			defaultName.Trim();
			if (defaultName.IsEmpty()) defaultName = "note";
			defaultName.ReplaceAll("/", "_");
			defaultName << ".md";
			BMessage* doneMsg = new BMessage(MSG_EXPORT_SINGLE_DONE);
			doneMsg->AddInt64("note_id", reqId);
			fSingleNoteExportPanel->SetMessage(doneMsg);
			delete doneMsg;
			fSingleNoteExportPanel->SetSaveText(defaultName.String());
			fSingleNoteExportPanel->Show();
			break;
		}
		case MSG_EXPORT_SINGLE_DONE: {
			delete fSingleNoteExportPanel; fSingleNoteExportPanel = nullptr;
			UpdateIfNeeded();
			int64_t exportId = fCurrentNoteId;
			msg->FindInt64("note_id", &exportId);
			entry_ref dirRef;
			const char* name = nullptr;
			if (exportId >= 0 && msg->FindRef("directory", &dirRef) == B_OK
				&& msg->FindString("name", &name) == B_OK) {
				if (ExportManager::ExportNoteToFile(fDb, exportId, dirRef, name)) {
					(new BAlert(B_TRANSLATE("Export complete"),
						B_TRANSLATE("Note exported to Markdown (.md)."),
						B_TRANSLATE("OK")))->Go();
				}
			}
			break;
		}
		case 'tknd':
			break;
		case MSG_RESTORE_NOTE: {
			int64_t rId = fCurrentNoteId;
			msg->FindInt64("note_id", &rId);
			if (rId >= 0) {
				fDb.RestoreNote(rId);
				fCurrentNoteId = -1;
				fLoading = true;
				fTitleEdit->SetText("");
				fBodyEdit->SetPlainTextAndHighlight("");
				fPreviewView->SetText("");
				fLoading = false;
				UpdateStatusBar();
				ReloadNotebooks(fCurrentNotebookId);
				ReloadNotes(fSearchBox->Text());
				if (fNotesList->CountItems() > 0)
					fNotesList->Select(0);
			}
			break;
		}
		case MSG_EMPTY_TRASH: {
			if (fDb.CountTrashNotes() == 0)
				break;
			BAlert* alert = new BAlert(B_TRANSLATE("Empty trash"),
				B_TRANSLATE("Are you sure you want to permanently delete all notes in Trash?"),
				B_TRANSLATE("Cancel"), B_TRANSLATE("Empty trash"), nullptr,
				B_WIDTH_AS_USUAL, B_WARNING_ALERT);
			if (alert->Go() == 1) {
				fDb.EmptyTrash();
				if (fCurrentNotebookId == -1) {
					fCurrentNoteId = -1;
					fLoading = true;
					fTitleEdit->SetText("");
					fBodyEdit->SetPlainTextAndHighlight("");
					fPreviewView->SetText("");
					fLoading = false;
					UpdateStatusBar();
				}
				ReloadNotebooks(fCurrentNotebookId);
				ReloadNotes(fSearchBox->Text());
			}
			break;
		}
		case MSG_DEL_NOTE: {
			int64_t targetId = -1;
			if (msg->FindInt64("note_id", &targetId) != B_OK || targetId < 0) {
				int32 sel = fNotesList->CurrentSelection();
				if (sel >= 0) {
					auto* ni = dynamic_cast<NoteItem*>(fNotesList->ItemAt(sel));
					if (ni != nullptr)
						targetId = ni->Id();
				}
				if (targetId < 0)
					targetId = fCurrentNoteId;
			}
			if (targetId < 0)
				break;

			if (fCurrentNotebookId != -1) {
				fDb.MoveNoteToTrash(targetId);
				if (targetId == fCurrentNoteId) {
					fCurrentNoteId = -1;
					fLoading = true;
					fTitleEdit->SetText("");
					fBodyEdit->SetPlainTextAndHighlight("");
					fPreviewView->SetText("");
					fLoading = false;
					UpdateStatusBar();
				}
				ReloadNotebooks(fCurrentNotebookId);
				ReloadNotes(fSearchBox->Text());
				if (fNotesList->CountItems() > 0) {
					fNotesList->Select(0);
					auto* ni = dynamic_cast<NoteItem*>(fNotesList->ItemAt(0));
					if (ni != nullptr) LoadNote(ni->Id());
				}
			} else {
				BAlert* confirm = new BAlert(B_TRANSLATE("Confirmation"),
					B_TRANSLATE("Are you sure you want to delete the selected note?"),
					B_TRANSLATE("Cancel"), B_TRANSLATE("Delete"), nullptr, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
				if (confirm->Go() == 1) {
					fDb.DeleteNote(targetId);
					if (targetId == fCurrentNoteId) {
						fCurrentNoteId = -1;
						fLoading = true;
						fTitleEdit->SetText("");
						fBodyEdit->SetPlainTextAndHighlight("");
						fPreviewView->SetText("");
						fLoading = false;
						UpdateStatusBar();
					}
					ReloadNotebooks(-1);
					ReloadNotes("");
					if (fNotesList->CountItems() > 0) {
						fNotesList->Select(0);
						auto* ni = dynamic_cast<NoteItem*>(fNotesList->ItemAt(0));
						if (ni != nullptr) LoadNote(ni->Id());
					}
				}
			}
			break;
		}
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
			if (fExportPanel != nullptr) fExportPanel->Hide();
			UpdateIfNeeded();
			entry_ref dirRef;
			if (msg->FindRef("refs", &dirRef) == B_OK) {
				BWindow* progWin = new BWindow(BRect(0, 0, 320, 74), B_TRANSLATE("Exporting…"),
					B_FLOATING_WINDOW_LOOK, B_MODAL_APP_WINDOW_FEEL, B_NOT_RESIZABLE | B_NOT_ZOOMABLE);
				BStatusBar* bar = new BStatusBar("prog", B_TRANSLATE("Exporting notes to Markdown (.md)…"));
				bar->SetMaxValue(100.0f);
				BLayoutBuilder::Group<>(progWin, B_VERTICAL, 0).SetInsets(14, 14, 14, 14).Add(bar);
				progWin->CenterOnScreen();
				progWin->Show();
				progWin->Lock();
				bar->Update(35.0f);
				progWin->UpdateIfNeeded();
				progWin->Unlock();

				int32 count = ExportManager::ExportNotebookToDir(fDb, fCurrentNotebookId, dirRef);

				progWin->Lock();
				bar->Update(65.0f);
				progWin->UpdateIfNeeded();
				progWin->Quit();
				UpdateIfNeeded();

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
			if (fTkaSavePanel != nullptr) fTkaSavePanel->Hide();
			UpdateIfNeeded();
			entry_ref dirRef;
			const char* name = nullptr;
			if (msg->FindRef("directory", &dirRef) == B_OK && msg->FindString("name", &name) == B_OK) {
				BWindow* progWin = new BWindow(BRect(0, 0, 320, 74), B_TRANSLATE("Exporting…"),
					B_FLOATING_WINDOW_LOOK, B_MODAL_APP_WINDOW_FEEL, B_NOT_RESIZABLE | B_NOT_ZOOMABLE);
				BStatusBar* bar = new BStatusBar("prog", B_TRANSLATE("Creating .tka backup archive…"));
				bar->SetMaxValue(100.0f);
				BLayoutBuilder::Group<>(progWin, B_VERTICAL, 0).SetInsets(14, 14, 14, 14).Add(bar);
				progWin->CenterOnScreen();
				progWin->Show();
				progWin->Lock();
				bar->Update(40.0f);
				progWin->UpdateIfNeeded();
				progWin->Unlock();

				int32 count = ExportManager::ExportToTankaFile(fDb, fCurrentNotebookId, dirRef, name);

				progWin->Lock();
				bar->Update(60.0f);
				progWin->UpdateIfNeeded();
				progWin->Quit();
				UpdateIfNeeded();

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
			if (fLoading)
				break;
			int32 idx = fNotebooksList->CurrentSelection();
			if (idx >= 0) {
				SaveCurrentNote();
				auto* item = dynamic_cast<NotebookItem*>(fNotebooksList->ItemAt(idx));
				if (item != nullptr) {
					fCurrentTag.clear();
					fTagsList->SetSelectionMessage(nullptr);
					fTagsList->DeselectAll();
					fTagsList->SetSelectionMessage(new BMessage(MSG_SELECT_TAG));
					fCurrentNotebookId = item->Id();
					ReloadNotes(fSearchBox->Text());
					if (fNotesList->CountItems() > 0) {
						fNotesList->Select(0);
						auto* firstNote = dynamic_cast<NoteItem*>(fNotesList->ItemAt(0));
						if (firstNote != nullptr)
							LoadNote(firstNote->Id());
					}
				}
			}
			break;
		}
		case MSG_SELECT_TAG: {
			if (fLoading)
				break;
			int32 idx = fTagsList->CurrentSelection();
			if (idx >= 0) {
				SaveCurrentNote();
				auto* item = dynamic_cast<TagItem*>(fTagsList->ItemAt(idx));
				if (item != nullptr) {
					fCurrentTag = item->TagName();
					fNotebooksList->SetSelectionMessage(nullptr);
					fNotebooksList->DeselectAll();
					fNotebooksList->SetSelectionMessage(new BMessage(MSG_SELECT_NOTEBOOK));
					ReloadNotes("");
					if (fNotesList->CountItems() > 0) {
						fNotesList->Select(0);
						auto* firstNote = dynamic_cast<NoteItem*>(fNotesList->ItemAt(0));
						if (firstNote != nullptr)
							LoadNote(firstNote->Id());
					}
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
			static_cast<ClearableSearchControl*>(fSearchBox)->UpdateClearVisibility();
			SaveCurrentNote();
			if (fSearchBox->Text()[0] != '\0' && !fCurrentTag.empty()) {
				fCurrentTag.clear();
				fTagsList->SetSelectionMessage(nullptr);
				fTagsList->DeselectAll();
				fTagsList->SetSelectionMessage(new BMessage(MSG_SELECT_TAG));
			}
			ReloadNotes(fSearchBox->Text());
			break;
		case MSG_FOCUS_SEARCH:
			fSearchBox->MakeFocus(true);
			break;
		case MSG_TOGGLE_FIND_BAR: {
			if (fFindBar->IsHidden()) {
				fFindBar->Show();
				fFindInput->MakeFocus(true);
			} else {
				fFindBar->Hide();
				fBodyEdit->SetSearchHighlight(-1, -1);
				fBodyEdit->MakeFocus(true);
			}
			break;
		}
		case MSG_FIND_NEXT: {
			BString needle(fFindInput->Text());
			if (needle.IsEmpty())
				break;
			BString haystack(fBodyEdit->Text());
			int32 s = 0, e = 0;
			fBodyEdit->GetSelection(&s, &e);
			int32 found = haystack.IFindFirst(needle, e);
			if (found < 0)
				found = haystack.IFindFirst(needle, 0);
			if (found >= 0) {
				fBodyEdit->Select(found, found + needle.Length());
				fBodyEdit->SetSearchHighlight(found, found + needle.Length());
				fBodyEdit->ScrollToOffset(found);
			} else {
				fBodyEdit->SetSearchHighlight(-1, -1);
			}
			break;
		}
		case MSG_REPLACE_ONE: {
			BString needle(fFindInput->Text());
			if (needle.IsEmpty())
				break;
			int32 s = 0, e = 0;
			fBodyEdit->GetSelection(&s, &e);
			BString haystack(fBodyEdit->Text());
			BString selected;
			if (e > s)
				haystack.CopyInto(selected, s, e - s);
			if (selected.ICompare(needle) != 0) {
				int32 found = haystack.IFindFirst(needle, s);
				if (found < 0)
					found = haystack.IFindFirst(needle, 0);
				if (found >= 0) {
					s = found;
					e = found + needle.Length();
					selected = needle;
				}
			}
			if (selected.ICompare(needle) == 0) {
				fBodyEdit->ReplaceRangeWithUndo(s, e, fReplaceInput->Text());
			}
			PostMessage(MSG_FIND_NEXT);
			break;
		}
		case MSG_REPLACE_ALL: {
			BString needle(fFindInput->Text());
			if (needle.IsEmpty())
				break;
			BString haystack(fBodyEdit->Text());
			BString repl(fReplaceInput->Text());
			haystack.IReplaceAll(needle.String(), repl.String());
			fBodyEdit->ReplaceAllWithUndo(haystack.String());
			fBodyEdit->SetSearchHighlight(-1, -1);
			SaveCurrentNote();
			break;
		}
		case MSG_CLEAR_SEARCH:
			fSearchBox->SetModificationMessage(nullptr);
			fSearchBox->SetText("");
			fSearchBox->SetModificationMessage(new BMessage(MSG_SEARCH));
			static_cast<ClearableSearchControl*>(fSearchBox)->UpdateClearVisibility();
			if (!fCurrentTag.empty()) {
				fCurrentTag.clear();
				fTagsList->SetSelectionMessage(nullptr);
				fTagsList->DeselectAll();
				fTagsList->SetSelectionMessage(new BMessage(MSG_SELECT_TAG));
			}
			fCurrentNotebookId = 0;
			fNotebooksList->SetSelectionMessage(nullptr);
			fNotebooksList->Select(0);
			fNotebooksList->SetSelectionMessage(new BMessage(MSG_SELECT_NOTEBOOK));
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
		case MSG_TOGGLE_TASK: {
			int32 lineIdx = -1;
			if (fCurrentNoteId >= 0 && msg->FindInt32("line_index", &lineIdx) == B_OK && lineIdx >= 0) {
				const char* buf = fBodyEdit->Text();
				int32 len = fBodyEdit->TextLength();
				int32 curLine = 0;
				int32 pos = 0;
				while (pos < len && curLine < lineIdx) {
					if (buf[pos] == '\n')
						++curLine;
					++pos;
				}
				if (curLine == lineIdx && pos + 5 <= len) {
					if (strncmp(buf + pos, "- [ ]", 5) == 0) {
						fBodyEdit->ReplaceRangeWithUndo(pos, pos + 5, "- [x]");
					} else if (strncmp(buf + pos, "- [x]", 5) == 0 || strncmp(buf + pos, "- [X]", 5) == 0) {
						fBodyEdit->ReplaceRangeWithUndo(pos, pos + 5, "- [ ]");
					}
				}
			}
			break;
		}
		case MSG_MD_TASK:
			PrefixLine("- [ ] ");
			break;
		case MSG_MD_WIKILINK:
			WrapSelection("[[", "]]");
			break;
		case MSG_OPEN_WIKILINK: {
			const char* title = nullptr;
			if (msg->FindString("title", &title) == B_OK && title != nullptr && title[0] != '\0') {
				SaveCurrentNote();
				auto matches = fDb.FindNotesByTitle(title);
				if (matches.size() > 1) {
					BPopUpMenu* pickMenu = new BPopUpMenu("pick_note", false, false);
					for (const auto& m : matches) {
						BString label;
						label.SetToFormat("%s  [%s]", m.title.c_str(), fDb.GetNotebookName(m.notebookId).c_str());
						BMessage* openMsg = new BMessage(MSG_OPEN_NOTE_ID);
						openMsg->AddInt64("note_id", m.id);
						pickMenu->AddItem(new IconMenuItem(label.String(), openMsg,
							VectorIcons::Create(VICON_NEW_NOTE, 16)));
					}
					pickMenu->SetTargetForItems(this);
					BPoint pt;
					if (msg->FindPoint("screen_pt", &pt) != B_OK)
						pt = Frame().LeftTop() + BPoint(300, 200);
					pickMenu->Go(pt, true, true, true);
					break;
				}

				int64_t targetId = matches.empty() ? -1 : matches[0].id;
				if (targetId < 0) {
					int64_t targetNb = fCurrentNotebookId;
					if (targetNb <= 0) {
						auto nbs = fDb.GetNotebooks();
						targetNb = nbs.empty() ? fDb.CreateNotebook(B_TRANSLATE("General")) : nbs[0].id;
					}
					targetId = fDb.CreateNote(targetNb, title, "");
				}
				if (targetId > 0) {
					BMessage openMsg(MSG_OPEN_NOTE_ID);
					openMsg.AddInt64("note_id", targetId);
					PostMessage(&openMsg);
				}
			}
			break;
		}
		case MSG_OPEN_NOTE_ID: {
			int64_t targetId = -1;
			if (msg->FindInt64("note_id", &targetId) == B_OK && targetId > 0) {
				NoteData targetData;
				if (fDb.GetNote(targetId, targetData)) {
					fLoading = true;
					fCurrentTag.clear();
					fTagsList->SetSelectionMessage(nullptr);
					fTagsList->DeselectAll();
					fTagsList->SetSelectionMessage(new BMessage(MSG_SELECT_TAG));

					fCurrentNotebookId = targetData.notebookId;
					fNotebooksList->SetSelectionMessage(nullptr);
					ReloadNotebooks(targetData.notebookId);
					fNotebooksList->SetSelectionMessage(new BMessage(MSG_SELECT_NOTEBOOK));

					fSearchBox->SetModificationMessage(nullptr);
					fSearchBox->SetText(targetData.title.c_str());
					fSearchBox->SetModificationMessage(new BMessage(MSG_SEARCH));
					static_cast<ClearableSearchControl*>(fSearchBox)->UpdateClearVisibility();

					fNotesList->SetSelectionMessage(nullptr);
					for (int32 i = fNotesList->CountItems() - 1; i >= 0; --i)
						delete fNotesList->RemoveItem(i);
					fNotesList->AddItem(new NoteItem(targetData.id, targetData.notebookId, targetData.title, ""));
					fNotesList->Select(0);
					fNotesList->SetSelectionMessage(new BMessage(MSG_SELECT_NOTE));

					fLoading = false;
					LoadNote(targetId);
				}
			}
			break;
		}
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
			fSettings.spellCheck = fBodyEdit->IsSpellCheckEnabled();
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
			if (msg->FindBool("ed_spell_check", &fSettings.spellCheck) == B_OK)
				fBodyEdit->SetSpellCheckEnabled(fSettings.spellCheck);
			msg->FindBool("ed_auto_backup", &fSettings.autoBackup);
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
		case MSG_SPELL_READY: {
			fBodyEdit->HighlightSyntax();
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
	UpdateStatusBar();
	ReloadNotebooks(fCurrentNotebookId);
	ReloadNotes(fSearchBox->Text());

	if (fNotesList->CountItems() > 0)
		fNotesList->Select(0);
}

void TankaWindow::ReloadTags()
{
	if (fTagsList == nullptr)
		return;
	fTagsList->SetSelectionMessage(nullptr);
	for (int32 i = fTagsList->CountItems() - 1; i >= 0; --i)
		delete fTagsList->RemoveItem(i);

	auto tags = fDb.GetAllTags();
	int32 reselectIdx = -1;
	for (const auto& t : tags) {
		fTagsList->AddItem(new TagItem(t.name, t.count));
		if (!fCurrentTag.empty() && t.name == fCurrentTag)
			reselectIdx = fTagsList->CountItems() - 1;
	}
	if (reselectIdx >= 0)
		fTagsList->Select(reselectIdx);
	fTagsList->SetSelectionMessage(new BMessage(MSG_SELECT_TAG));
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
	int32 trashCount = fDb.CountTrashNotes();
	BString trashLabel;
	if (trashCount > 0)
		trashLabel.SetToFormat(B_TRANSLATE("Trash (%d)"), (int)trashCount);
	else
		trashLabel = B_TRANSLATE("Trash");
	fNotebooksList->AddItem(new NotebookItem(-1, trashLabel.String()));
	if (selectId == -1)
		selectIndex = fNotebooksList->CountItems() - 1;

	fNotebooksList->Select(selectIndex);
	ReloadTags();
}

void TankaWindow::ReloadNotes(const char* query)
{
	for (int32 i = fNotesList->CountItems() - 1; i >= 0; --i)
		delete fNotesList->RemoveItem(i);

	fNotesList->SetTrashMode(fCurrentNotebookId == -1);
	auto notes = (fCurrentNotebookId == -1)
		? fDb.GetTrashNotes()
		: (!fCurrentTag.empty() ? fDb.SearchNotesByTag(fCurrentTag) : fDb.SearchNotes(fCurrentNotebookId, query ? query : ""));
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
	ReloadTags();
}
