#include "NotebookDialog.h"

#include <Button.h>
#include <Catalog.h>
#include <LayoutBuilder.h>
#include <TextControl.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "NotebookDialog"

enum {
	MSG_OK = 'nbok',
	MSG_CANCEL = 'nbcn'
};

NotebookDialog::NotebookDialog(BMessenger target, uint32 what, const char* title,
	const char* buttonLabel, const char* initialText)
	: BWindow(BRect(250, 250, 560, 355), title ? title : B_TRANSLATE("New notebook"),
		B_MODAL_WINDOW_LOOK, B_MODAL_APP_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS),
	  fTarget(target),
	  fWhat(what)
{
	fNameInput = new BTextControl("nb_name", B_TRANSLATE("Notebook name:"),
		initialText ? initialText : "", new BMessage(MSG_OK));
	BButton* cancelBtn = new BButton("cancel", B_TRANSLATE("Cancel"), new BMessage(MSG_CANCEL));
	BButton* okBtn = new BButton("ok", buttonLabel ? buttonLabel : B_TRANSLATE("Create"), new BMessage(MSG_OK));
	okBtn->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 10)
		.SetInsets(12)
		.Add(fNameInput)
		.AddGroup(B_HORIZONTAL, 8)
			.AddGlue()
			.Add(cancelBtn)
			.Add(okBtn)
		.End();

	fNameInput->MakeFocus(true);
	if (initialText != nullptr && initialText[0] != '\0')
		fNameInput->TextView()->SelectAll();
}

void NotebookDialog::MessageReceived(BMessage* msg)
{
	switch (msg->what) {
		case MSG_OK: {
			BString name(fNameInput->Text());
			name.Trim();
			if (!name.IsEmpty()) {
				BMessage reply(fWhat);
				reply.AddString("name", name.String());
				fTarget.SendMessage(&reply);
			}
			PostMessage(B_QUIT_REQUESTED);
			break;
		}
		case MSG_CANCEL:
			PostMessage(B_QUIT_REQUESTED);
			break;
		default:
			BWindow::MessageReceived(msg);
	}
}
