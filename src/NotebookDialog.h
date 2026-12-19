#ifndef NOTEBOOK_DIALOG_H
#define NOTEBOOK_DIALOG_H

#include <Window.h>
#include <Messenger.h>

class BTextControl;

class NotebookDialog : public BWindow {
public:
	NotebookDialog(BMessenger target, uint32 what, const char* title = "Nowy notatnik",
		const char* buttonLabel = "Utwórz", const char* initialText = "");
	void MessageReceived(BMessage* msg) override;

private:
	BMessenger fTarget;
	uint32 fWhat;
	BTextControl* fNameInput;
};

#endif // NOTEBOOK_DIALOG_H
