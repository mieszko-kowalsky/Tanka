#include "SettingsManager.h"

#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>

static status_t GetSettingsPath(BPath& path)
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path);
	if (status != B_OK)
		return status;
	path.Append("Tanka");
	create_directory(path.Path(), 0755);
	path.Append("settings.msg");
	return B_OK;
}

void SettingsManager::Load(AppSettings& outSettings)
{
	BPath path;
	if (GetSettingsPath(path) != B_OK)
		return;

	BFile file(path.Path(), B_READ_ONLY);
	if (file.InitCheck() != B_OK)
		return;

	BMessage msg;
	if (msg.Unflatten(&file) != B_OK)
		return;

	msg.FindRect("window_frame", &outSettings.windowFrame);
	msg.FindFloat("col_w0", &outSettings.colWeight0);
	msg.FindFloat("col_w1", &outSettings.colWeight1);
	msg.FindFloat("col_w2", &outSettings.colWeight2);
	msg.FindFloat("ed_w0", &outSettings.editorWeight0);
	msg.FindFloat("ed_w1", &outSettings.editorWeight1);
	msg.FindInt32("view_mode", &outSettings.viewMode);

	BString fam;
	if (msg.FindString("ed_font_family", &fam) == B_OK)
		outSettings.editorFontFamily = fam.String();
	msg.FindFloat("ed_font_size", &outSettings.editorFontSize);
	msg.FindBool("ed_use_bg", &outSettings.useCustomEditorBg);
	msg.FindColor("ed_bg_color", &outSettings.editorBgColor);
	msg.FindBool("show_line_numbers", &outSettings.showLineNumbers);
	msg.FindBool("spell_check", &outSettings.spellCheck);
	msg.FindBool("auto_backup", &outSettings.autoBackup);

	BString lang;
	if (msg.FindString("language", &lang) == B_OK)
		outSettings.language = lang.String();
}

void SettingsManager::Save(const AppSettings& settings)
{
	BPath path;
	if (GetSettingsPath(path) != B_OK)
		return;

	BMessage msg('tkst');
	msg.AddRect("window_frame", settings.windowFrame);
	msg.AddFloat("col_w0", settings.colWeight0);
	msg.AddFloat("col_w1", settings.colWeight1);
	msg.AddFloat("col_w2", settings.colWeight2);
	msg.AddFloat("ed_w0", settings.editorWeight0);
	msg.AddFloat("ed_w1", settings.editorWeight1);
	msg.AddInt32("view_mode", settings.viewMode);
	msg.AddString("ed_font_family", settings.editorFontFamily.c_str());
	msg.AddFloat("ed_font_size", settings.editorFontSize);
	msg.AddBool("ed_use_bg", settings.useCustomEditorBg);
	msg.AddColor("ed_bg_color", settings.editorBgColor);
	msg.AddBool("show_line_numbers", settings.showLineNumbers);
	msg.AddBool("spell_check", settings.spellCheck);
	msg.AddBool("auto_backup", settings.autoBackup);
	msg.AddString("language", settings.language.c_str());

	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() == B_OK)
		msg.Flatten(&file);
}
