#include "NotebookDialog.h"

#include <Button.h>
#include <LayoutBuilder.h>
#include <TextControl.h>

enum {
	MSG_OK = 'nbok',
	MSG_CANCEL = 'nbcn'
};

NotebookDialog::NotebookDialog(BMessenger target, uint32 what, const char* title,
	const char* buttonLabel, const char* initialText)
	: BWindow(BRect(250, 250, 560, 355), title,
		B_MODAL_WINDOW_LOOK, B_MODAL_APP_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS),
	  fTarget(target),
	  fWhat(what)
{
	fNameInput = new BTextControl("nb_name", "Nazwa notatnika:", initialText ? initialText : "", new BMessage(MSG_OK));
	BButton* cancelBtn = new BButton("cancel", "Anuluj", new BMessage(MSG_CANCEL));
	BButton* okBtn = new BButton("ok", buttonLabel, new BMessage(MSG_OK));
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
