#include "EditorSettingsWindow.h"

#include <Button.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <ColorControl.h>
#include <Font.h>
#include <LayoutBuilder.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <SeparatorView.h>
#include <Slider.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "EditorSettingsWindow"

enum {
	MSG_FONT_SELECTED = 'fnts',
	MSG_SIZE_CHANGED = 'szch',
	MSG_LINE_NUMS_TOGGLED = 'lntg',
	MSG_BG_TOGGLED = 'bgtg',
	MSG_COLOR_CHANGED = 'clch',
	MSG_RESET_DEFAULTS = 'rsdf'
};

EditorSettingsWindow::EditorSettingsWindow(BMessenger target, uint32 updateMsg,
	const AppSettings& current)
	: BWindow(BRect(240, 180, 660, 480), B_TRANSLATE("Editor settings"),
		B_TITLED_WINDOW_LOOK, B_FLOATING_APP_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS),
	  fTarget(target),
	  fUpdateMsg(updateMsg),
	  fSettings(current)
{
	BPopUpMenu* fontMenu = new BPopUpMenu(B_TRANSLATE("Font"));
	BMenuItem* defaultItem = new BMenuItem(B_TRANSLATE("Default (monospace)"),
		new BMessage(MSG_FONT_SELECTED));
	if (fSettings.editorFontFamily.empty())
		defaultItem->SetMarked(true);
	fontMenu->AddItem(defaultItem);
	fontMenu->AddSeparatorItem();

	int32 numFamilies = count_font_families();
	for (int32 i = 0; i < numFamilies; ++i) {
		font_family family;
		uint32 flags = 0;
		if (get_font_family(i, &family, &flags) == B_OK) {
			BMessage* msg = new BMessage(MSG_FONT_SELECTED);
			msg->AddString("family", family);
			BMenuItem* item = new BMenuItem(family, msg);
			if (fSettings.editorFontFamily == family)
				item->SetMarked(true);
			fontMenu->AddItem(item);
		}
	}

	fFontMenuField = new BMenuField("font_field", B_TRANSLATE("Editor font:"), fontMenu);

	BString sizeLabel;
	sizeLabel.SetToFormat("%s %d pt", B_TRANSLATE("Font size:"), (int)fSettings.editorFontSize);
	fSizeSlider = new BSlider("size_slider", sizeLabel.String(),
		new BMessage(MSG_SIZE_CHANGED), 9, 28, B_HORIZONTAL);
	fSizeSlider->SetModificationMessage(new BMessage(MSG_SIZE_CHANGED));
	fSizeSlider->SetHashMarks(B_HASH_MARKS_BOTTOM);
	fSizeSlider->SetHashMarkCount(10);
	fSizeSlider->SetLimitLabels("9 pt", "28 pt");
	fSizeSlider->SetValue(static_cast<int32>(fSettings.editorFontSize));

	fLineNumbersCheck = new BCheckBox("line_nums", B_TRANSLATE("Show line numbers"),
		new BMessage(MSG_LINE_NUMS_TOGGLED));
	fLineNumbersCheck->SetValue(fSettings.showLineNumbers ? B_CONTROL_ON : B_CONTROL_OFF);

	fCustomBgCheck = new BCheckBox("custom_bg", B_TRANSLATE("Custom editor background color"),
		new BMessage(MSG_BG_TOGGLED));
	fCustomBgCheck->SetValue(fSettings.useCustomEditorBg ? B_CONTROL_ON : B_CONTROL_OFF);

	fColorControl = new BColorControl(B_ORIGIN, B_CELLS_32x8, 7.0f, "bg_color",
		new BMessage(MSG_COLOR_CHANGED));
	fColorControl->SetValue(fSettings.editorBgColor);
	fColorControl->SetEnabled(fSettings.useCustomEditorBg);

	BButton* resetBtn = new BButton("reset", B_TRANSLATE("Reset defaults"),
		new BMessage(MSG_RESET_DEFAULTS));
	BButton* closeBtn = new BButton("close", B_TRANSLATE("Close"),
		new BMessage(B_QUIT_REQUESTED));
	closeBtn->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 10)
		.SetInsets(14)
		.Add(fFontMenuField)
		.Add(fSizeSlider)
		.Add(fLineNumbersCheck)
		.Add(new BSeparatorView(B_HORIZONTAL))
		.Add(fCustomBgCheck)
		.Add(fColorControl)
		.AddStrut(4)
		.AddGroup(B_HORIZONTAL, 8)
			.Add(resetBtn)
			.AddGlue()
			.Add(closeBtn)
		.End();
}

void EditorSettingsWindow::SendUpdatedSettings()
{
	BMessage msg(fUpdateMsg);
	msg.AddString("ed_font_family", fSettings.editorFontFamily.c_str());
	msg.AddFloat("ed_font_size", fSettings.editorFontSize);
	msg.AddBool("ed_use_bg", fSettings.useCustomEditorBg);
	msg.AddColor("ed_bg_color", fSettings.editorBgColor);
	msg.AddBool("ed_line_numbers", fSettings.showLineNumbers);
	fTarget.SendMessage(&msg);
}

void EditorSettingsWindow::MessageReceived(BMessage* msg)
{
	switch (msg->what) {
		case MSG_FONT_SELECTED: {
			const char* family = nullptr;
			if (msg->FindString("family", &family) == B_OK && family != nullptr)
				fSettings.editorFontFamily = family;
			else
				fSettings.editorFontFamily = "";
			SendUpdatedSettings();
			break;
		}
		case MSG_SIZE_CHANGED: {
			fSettings.editorFontSize = static_cast<float>(fSizeSlider->Value());
			BString label;
			label.SetToFormat("%s %d pt", B_TRANSLATE("Font size:"), (int)fSettings.editorFontSize);
			fSizeSlider->SetLabel(label.String());
			SendUpdatedSettings();
			break;
		}
		case MSG_LINE_NUMS_TOGGLED: {
			fSettings.showLineNumbers = (fLineNumbersCheck->Value() == B_CONTROL_ON);
			SendUpdatedSettings();
			break;
		}
		case MSG_BG_TOGGLED: {
			fSettings.useCustomEditorBg = (fCustomBgCheck->Value() == B_CONTROL_ON);
			fColorControl->SetEnabled(fSettings.useCustomEditorBg);
			SendUpdatedSettings();
			break;
		}
		case MSG_COLOR_CHANGED: {
			fSettings.editorBgColor = fColorControl->ValueAsColor();
			SendUpdatedSettings();
			break;
		}
		case MSG_RESET_DEFAULTS: {
			fSettings.editorFontFamily = "";
			fSettings.editorFontSize = 13.0f;
			fSettings.showLineNumbers = true;
			fSettings.useCustomEditorBg = false;
			fSettings.editorBgColor = ui_color(B_DOCUMENT_BACKGROUND_COLOR);

			BMenu* menu = fFontMenuField->Menu();
			if (menu != nullptr && menu->ItemAt(0) != nullptr)
				menu->ItemAt(0)->SetMarked(true);
			fSizeSlider->SetValue(13);
			BString label;
			label.SetToFormat("%s 13 pt", B_TRANSLATE("Font size:"));
			fSizeSlider->SetLabel(label.String());
			fLineNumbersCheck->SetValue(B_CONTROL_ON);
			fCustomBgCheck->SetValue(B_CONTROL_OFF);
			fColorControl->SetValue(fSettings.editorBgColor);
			fColorControl->SetEnabled(false);

			SendUpdatedSettings();
			break;
		}
		default:
			BWindow::MessageReceived(msg);
	}
}
