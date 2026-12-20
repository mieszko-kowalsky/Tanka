#ifndef EDITOR_SETTINGS_WINDOW_H
#define EDITOR_SETTINGS_WINDOW_H

#include "SettingsManager.h"
#include <Messenger.h>
#include <Window.h>

class BCheckBox;
class BColorControl;
class BMenuField;
class BSlider;

class EditorSettingsWindow : public BWindow {
public:
	EditorSettingsWindow(BMessenger target, uint32 updateMsg, const AppSettings& current);
	void MessageReceived(BMessage* msg) override;

private:
	void SendUpdatedSettings();

	BMessenger fTarget;
	uint32 fUpdateMsg;
	AppSettings fSettings;

	BMenuField* fFontMenuField;
	BSlider* fSizeSlider;
	BCheckBox* fLineNumbersCheck;
	BCheckBox* fCustomBgCheck;
	BColorControl* fColorControl;
};

#endif // EDITOR_SETTINGS_WINDOW_H
