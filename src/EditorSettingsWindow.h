#ifndef EDITOR_SETTINGS_WINDOW_H
#define EDITOR_SETTINGS_WINDOW_H

#include "SettingsManager.h"
#include <Messenger.h>
#include <Window.h>
#include <string>

class BCheckBox;
class BColorControl;
class BMenuField;
class BStringView;

class EditorSettingsWindow : public BWindow {
public:
	EditorSettingsWindow(BMessenger target, uint32 applyMsg,
		const AppSettings& current);

	void MessageReceived(BMessage* msg) override;

private:
	void UpdateSample();

	BMessenger fTarget;
	uint32 fApplyMsg;
	std::string fSelectedFamily;
	float fSelectedSize;

	BMenuField* fFontField;
	BMenuField* fSizeField;
	BCheckBox* fLineNumbersCheck;
	BCheckBox* fSpellCheckBox;
	BCheckBox* fAutoBackupBox;
	BCheckBox* fUseCustomBgCheck;
	BColorControl* fColorControl;
	BStringView* fPreviewSample;
};

#endif // EDITOR_SETTINGS_WINDOW_H
