#ifndef ICON_MENU_ITEM_H
#define ICON_MENU_ITEM_H

#include <MenuItem.h>

class BBitmap;

class IconMenuItem : public BMenuItem {
public:
	IconMenuItem(const char* label, BMessage* message, BBitmap* icon,
		char shortcut = 0, uint32 modifiers = 0);
	~IconMenuItem() override;

protected:
	void GetContentSize(float* width, float* height) override;
	void DrawContent() override;

private:
	BBitmap* fIcon;
};

#endif // ICON_MENU_ITEM_H
