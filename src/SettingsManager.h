#ifndef SETTINGS_MANAGER_H
#define SETTINGS_MANAGER_H

#include <InterfaceDefs.h>
#include <Rect.h>
#include <cstdint>
#include <string>

struct AppSettings {
	BRect windowFrame;
	float colWeight0;
	float colWeight1;
	float colWeight2;
	float editorWeight0;
	float editorWeight1;
	int32 viewMode;

	std::string editorFontFamily;
	float editorFontSize;
	bool useCustomEditorBg;
	rgb_color editorBgColor;
	bool showLineNumbers;
	bool spellCheck;
	bool autoBackup;
	std::string language;

	AppSettings()
		: windowFrame(50, 50, 1380, 840),
		  colWeight0(0.14f),
		  colWeight1(0.18f),
		  colWeight2(0.68f),
		  editorWeight0(0.50f),
		  editorWeight1(0.50f),
		  viewMode(0),
		  editorFontFamily(""),
		  editorFontSize(13.0f),
		  useCustomEditorBg(false),
		  editorBgColor(ui_color(B_DOCUMENT_BACKGROUND_COLOR)),
		  showLineNumbers(true),
		  spellCheck(true),
		  autoBackup(true),
		  language("auto")
	{
	}
};

class SettingsManager {
public:
	static void Load(AppSettings& settings);
	static void Save(const AppSettings& settings);
};

#endif // SETTINGS_MANAGER_H
