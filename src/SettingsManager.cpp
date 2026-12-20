#include "SettingsManager.h"

#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <Message.h>
#include <Path.h>

static bool GetSettingsPath(BPath& outPath)
{
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &outPath) != B_OK)
		return false;

	outPath.Append("Tanka");
	create_directory(outPath.Path(), 0755);
	outPath.Append("settings.msg");
	return true;
}

void SettingsManager::Load(AppSettings& settings)
{
	BPath path;
	if (!GetSettingsPath(path))
		return;

	BFile file(path.Path(), B_READ_ONLY);
	if (file.InitCheck() != B_OK)
		return;

	BMessage msg;
	if (msg.Unflatten(&file) != B_OK)
		return;

	BRect frame;
	if (msg.FindRect("window_frame", &frame) == B_OK && frame.IsValid())
		settings.windowFrame = frame;

	float w0 = 0, w1 = 0, w2 = 0;
	if (msg.FindFloat("col_w0", &w0) == B_OK && msg.FindFloat("col_w1", &w1) == B_OK
		&& msg.FindFloat("col_w2", &w2) == B_OK && w0 > 0.05f && w1 > 0.05f && w2 > 0.1f) {
		settings.colWeight0 = w0;
		settings.colWeight1 = w1;
		settings.colWeight2 = w2;
	}

	float ew0 = 0, ew1 = 0;
	if (msg.FindFloat("ed_w0", &ew0) == B_OK && msg.FindFloat("ed_w1", &ew1) == B_OK
		&& ew0 > 0.1f && ew1 > 0.1f) {
		settings.editorWeight0 = ew0;
		settings.editorWeight1 = ew1;
	}

	int32 mode = 0;
	if (msg.FindInt32("view_mode", &mode) == B_OK && mode >= 0 && mode <= 2)
		settings.viewMode = mode;

	const char* family = nullptr;
	if (msg.FindString("ed_font_family", &family) == B_OK && family != nullptr)
		settings.editorFontFamily = family;

	float fontSize = 0;
	if (msg.FindFloat("ed_font_size", &fontSize) == B_OK && fontSize >= 8.0f && fontSize <= 48.0f)
		settings.editorFontSize = fontSize;

	bool useBg = false;
	if (msg.FindBool("ed_use_bg", &useBg) == B_OK)
		settings.useCustomEditorBg = useBg;

	rgb_color bgCol;
	if (msg.FindColor("ed_bg_color", &bgCol) == B_OK)
		settings.editorBgColor = bgCol;

	bool lineNums = true;
	if (msg.FindBool("ed_line_numbers", &lineNums) == B_OK)
		settings.showLineNumbers = lineNums;

	const char* lang = nullptr;
	if (msg.FindString("language", &lang) == B_OK && lang != nullptr)
		settings.language = lang;
}

void SettingsManager::Save(const AppSettings& settings)
{
	BPath path;
	if (!GetSettingsPath(path))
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
	msg.AddBool("ed_line_numbers", settings.showLineNumbers);
	msg.AddString("language", settings.language.c_str());

	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() == B_OK)
		msg.Flatten(&file);
}
