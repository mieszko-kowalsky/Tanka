NAME = Tanka
TYPE = APP
APP_MIME_SIG = application/x-vnd.Tanka

SRCS = \
	src/main.cpp \
	src/TankaApp.cpp \
	src/DatabaseManager.cpp \
	src/SettingsManager.cpp \
	src/SpellChecker.cpp \
	src/QuickSwitcherWindow.cpp \
	src/VectorIcons.cpp \
	src/IconMenuItem.cpp \
	src/MarkdownRenderer.cpp \
	src/MarkdownEditorView.cpp \
	src/NoteItem.cpp \
	src/TagItem.cpp \
	src/NotebookItem.cpp \
	src/NotebookDialog.cpp \
	src/AboutWindow.cpp \
	src/ExportManager.cpp \
	src/NotebooksListView.cpp \
	src/NotesListView.cpp \
	src/EditorSettingsWindow.cpp \
	src/LineNumberView.cpp \
	src/TankaWindow.cpp

RDEFS = src/Tanka.rdef
LOCALES = pl src/Tanka.rdef

LIBS = be tracker translation textencoding shared sqlite3 localestub hunspell-1.7 hpdf stdc++

SYSTEM_INCLUDE_PATHS = /boot/system/develop/headers/private/shared /boot/system/develop/headers/hunspell
LOCAL_INCLUDE_PATHS = src
OPTIMIZE := FULL
WARNINGS = ALL

include $(BUILDHOME)/etc/makefile-engine
