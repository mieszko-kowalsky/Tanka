#ifndef SETTINGS_MANAGER_H
#define SETTINGS_MANAGER_H

#include <Rect.h>
#include <cstdint>

struct AppSettings {
	BRect windowFrame;
	float colWeight0;
	float colWeight1;
	float colWeight2;
	float editorWeight0;
	float editorWeight1;
	int32 viewMode;

	AppSettings()
		: windowFrame(50, 50, 1380, 840),
		  colWeight0(0.14f),
		  colWeight1(0.18f),
		  colWeight2(0.68f),
		  editorWeight0(0.50f),
		  editorWeight1(0.50f),
		  viewMode(0)
	{
	}
};

class SettingsManager {
public:
	static void Load(AppSettings& settings);
	static void Save(const AppSettings& settings);
};

#endif // SETTINGS_MANAGER_H
