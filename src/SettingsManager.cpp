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

	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() == B_OK)
		msg.Flatten(&file);
}
