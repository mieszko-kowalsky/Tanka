#include "EditorSettingsWindow.h"

#include <Button.h>
#include <Catalog.h>
#include <CheckBox.h>
#include <ColorControl.h>
#include <Font.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <SeparatorView.h>
#include <String.h>
#include <StringView.h>
#include <cstdio>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "EditorSettingsWindow"

enum {
	MSG_FONT_SELECTED = 'fnts',
	MSG_SIZE_SELECTED = 'szsl',
	MSG_TOGGLE_CUSTOM_BG = 'tgbg',
	MSG_COLOR_CHANGED = 'clch',
	MSG_RESET_DEFAULTS = 'rsdf',
	MSG_APPLY = 'aply'
};

EditorSettingsWindow::EditorSettingsWindow(BMessenger target, uint32 applyMsg,
	const AppSettings& current)
	: BWindow(BRect(0, 0, 400, 10), B_TRANSLATE("Editor settings"),
		B_FLOATING_WINDOW_LOOK, B_MODAL_APP_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS),
	  fTarget(target),
	  fApplyMsg(applyMsg),
	  fSelectedFamily(current.editorFontFamily),
	  fSelectedSize(current.editorFontSize)
{
	BPopUpMenu* fontMenu = new BPopUpMenu(B_TRANSLATE("System fixed font"));
	BMessage* defFontMsg = new BMessage(MSG_FONT_SELECTED);
	defFontMsg->AddString("family", "");
	BMenuItem* defItem = new BMenuItem(B_TRANSLATE("Default (be_fixed_font)"), defFontMsg);
	if (fSelectedFamily.empty())
		defItem->SetMarked(true);
	fontMenu->AddItem(defItem);
	fontMenu->AddSeparatorItem();

	int32 numFamilies = count_font_families();
	for (int32 i = 0; i < numFamilies; ++i) {
		font_family family;
		uint32 flags = 0;
		if (get_font_family(i, &family, &flags) == B_OK) {
			BMessage* fMsg = new BMessage(MSG_FONT_SELECTED);
			fMsg->AddString("family", family);
			BMenuItem* item = new BMenuItem(family, fMsg);
			if (fSelectedFamily == family)
				item->SetMarked(true);
			fontMenu->AddItem(item);
		}
	}
	fFontField = new BMenuField("font_field", B_TRANSLATE("Font:"), fontMenu);

	BPopUpMenu* sizeMenu = new BPopUpMenu("13");
	const float sizes[] = { 10.0f, 11.0f, 12.0f, 13.0f, 14.0f, 15.0f, 16.0f, 18.0f, 20.0f, 24.0f };
	for (float sz : sizes) {
		char label[16];
		snprintf(label, sizeof(label), "%.0f pt", sz);
		BMessage* sMsg = new BMessage(MSG_SIZE_SELECTED);
		sMsg->AddFloat("size", sz);
		BMenuItem* item = new BMenuItem(label, sMsg);
		if (static_cast<int>(sz) == static_cast<int>(fSelectedSize))
			item->SetMarked(true);
		sizeMenu->AddItem(item);
	}
	fSizeField = new BMenuField("size_field", B_TRANSLATE("Size:"), sizeMenu);

	fLineNumbersCheck = new BCheckBox("line_nums", B_TRANSLATE("Show line numbers"), nullptr);
	fLineNumbersCheck->SetValue(current.showLineNumbers ? B_CONTROL_ON : B_CONTROL_OFF);

	fSpellCheckBox = new BCheckBox("spell_chk", B_TRANSLATE("Check spelling while typing"), nullptr);
	fSpellCheckBox->SetValue(current.spellCheck ? B_CONTROL_ON : B_CONTROL_OFF);

	fAutoBackupBox = new BCheckBox("auto_bkp", B_TRANSLATE("Automatic database backup on exit (keep last 5)"), nullptr);
	fAutoBackupBox->SetValue(current.autoBackup ? B_CONTROL_ON : B_CONTROL_OFF);

	fUseCustomBgCheck = new BCheckBox("use_bg", B_TRANSLATE("Use custom editor background color"),
		new BMessage(MSG_TOGGLE_CUSTOM_BG));
	fUseCustomBgCheck->SetValue(current.useCustomEditorBg ? B_CONTROL_ON : B_CONTROL_OFF);

	fColorControl = new BColorControl(B_ORIGIN, B_CELLS_32x8, 6.0f, "bg_color",
		new BMessage(MSG_COLOR_CHANGED), true);
	fColorControl->SetValue(current.editorBgColor);
	fColorControl->SetEnabled(current.useCustomEditorBg);

	fPreviewSample = new BStringView("sample", B_TRANSLATE("AaBbCc 0123 — # Heading **Bold** `code`"));
	fPreviewSample->SetExplicitMinSize(BSize(360, 44));
	fPreviewSample->SetAlignment(B_ALIGN_CENTER);

	BButton* resetBtn = new BButton("reset", B_TRANSLATE("Reset to default"), new BMessage(MSG_RESET_DEFAULTS));
	BButton* cancelBtn = new BButton("cancel", B_TRANSLATE("Cancel"), new BMessage(B_QUIT_REQUESTED));
	BButton* applyBtn = new BButton("apply", B_TRANSLATE("Apply"), new BMessage(MSG_APPLY));
	applyBtn->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 10)
		.SetInsets(14, 14, 14, 14)
		.AddGroup(B_HORIZONTAL, 10)
			.Add(fFontField, 0.65f)
			.Add(fSizeField, 0.35f)
		.End()
		.Add(fLineNumbersCheck)
		.Add(fSpellCheckBox)
		.Add(fAutoBackupBox)
		.Add(new BSeparatorView(B_HORIZONTAL))
		.Add(fUseCustomBgCheck)
		.Add(fColorControl)
		.Add(fPreviewSample)
		.Add(new BSeparatorView(B_HORIZONTAL))
		.AddGroup(B_HORIZONTAL, 8)
			.Add(resetBtn)
			.AddGlue()
			.Add(cancelBtn)
			.Add(applyBtn)
		.End();

	UpdateSample();
	CenterOnScreen();
}

void EditorSettingsWindow::UpdateSample()
{
	BFont f(be_fixed_font);
	if (!fSelectedFamily.empty())
		f.SetFamilyAndStyle(fSelectedFamily.c_str(), nullptr);
	f.SetSize(fSelectedSize);
	fPreviewSample->SetFont(&f);

	bool useBg = (fUseCustomBgCheck->Value() == B_CONTROL_ON);
	rgb_color bg = useBg ? fColorControl->ValueAsColor() : ui_color(B_DOCUMENT_BACKGROUND_COLOR);
	bool isDark = (bg.red < 128);
	rgb_color fg = isDark ? make_color(235, 240, 245) : make_color(30, 34, 42);

	fPreviewSample->SetViewColor(bg);
	fPreviewSample->SetHighColor(fg);
	fPreviewSample->Invalidate();
}

void EditorSettingsWindow::MessageReceived(BMessage* msg)
{
	switch (msg->what) {
		case MSG_FONT_SELECTED: {
			const char* fam = nullptr;
			if (msg->FindString("family", &fam) == B_OK && fam != nullptr) {
				fSelectedFamily = fam;
				UpdateSample();
			}
			break;
		}
		case MSG_SIZE_SELECTED: {
			if (msg->FindFloat("size", &fSelectedSize) == B_OK)
				UpdateSample();
			break;
		}
		case MSG_TOGGLE_CUSTOM_BG: {
			bool enabled = (fUseCustomBgCheck->Value() == B_CONTROL_ON);
			fColorControl->SetEnabled(enabled);
			UpdateSample();
			break;
		}
		case MSG_COLOR_CHANGED:
			UpdateSample();
			break;
		case MSG_RESET_DEFAULTS: {
			fSelectedFamily = "";
			fSelectedSize = 13.0f;
			fLineNumbersCheck->SetValue(B_CONTROL_ON);
			fSpellCheckBox->SetValue(B_CONTROL_ON);
			fAutoBackupBox->SetValue(B_CONTROL_ON);
			fUseCustomBgCheck->SetValue(B_CONTROL_OFF);
			fColorControl->SetValue(make_color(30, 34, 42));
			fColorControl->SetEnabled(false);
			UpdateSample();
			break;
		}
		case MSG_APPLY: {
			BMessage apply(fApplyMsg);
			apply.AddString("ed_font_family", fSelectedFamily.c_str());
			apply.AddFloat("ed_font_size", fSelectedSize);
			apply.AddBool("ed_use_bg", fUseCustomBgCheck->Value() == B_CONTROL_ON);
			apply.AddColor("ed_bg_color", fColorControl->ValueAsColor());
			apply.AddBool("ed_line_numbers", fLineNumbersCheck->Value() == B_CONTROL_ON);
			apply.AddBool("ed_spell_check", fSpellCheckBox->Value() == B_CONTROL_ON);
			apply.AddBool("ed_auto_backup", fAutoBackupBox->Value() == B_CONTROL_ON);
			fTarget.SendMessage(&apply);
			PostMessage(B_QUIT_REQUESTED);
			break;
		}
		default:
			BWindow::MessageReceived(msg);
	}
}
