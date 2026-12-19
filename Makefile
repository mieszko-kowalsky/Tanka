NAME = Tanka
TYPE = APP
APP_MIME_SIG = application/x-vnd.Tanka

SRCS = \
	src/main.cpp \
	src/TankaApp.cpp \
	src/DatabaseManager.cpp \
	src/SettingsManager.cpp \
	src/VectorIcons.cpp \
	src/IconMenuItem.cpp \
	src/MarkdownRenderer.cpp \
	src/MarkdownEditorView.cpp \
	src/NoteItem.cpp \
	src/NotebookItem.cpp \
	src/NotebookDialog.cpp \
	src/AboutWindow.cpp \
	src/TankaWindow.cpp

RDEFS = src/Tanka.rdef src/Tanka.rdef

LIBS = be shared sqlite3 stdc++

SYSTEM_INCLUDE_PATHS = /boot/system/develop/headers/private/shared
LOCAL_INCLUDE_PATHS = src
OPTIMIZE := FULL
WARNINGS = ALL

include $(BUILDHOME)/etc/makefile-engine
