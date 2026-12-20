#include "IconMenuItem.h"

#include <Bitmap.h>
#include <Menu.h>

IconMenuItem::IconMenuItem(const char* label, BMessage* message, BBitmap* icon,
	char shortcut, uint32 modifiers)
	: BMenuItem(label, message, shortcut, modifiers),
	  fIcon(icon)
{
}

IconMenuItem::IconMenuItem(BMenu* menu, BBitmap* icon)
	: BMenuItem(menu),
	  fIcon(icon)
{
}

IconMenuItem::~IconMenuItem()
{
	delete fIcon;
}

void IconMenuItem::GetContentSize(float* width, float* height)
{
	BMenuItem::GetContentSize(width, height);
	if (fIcon != nullptr) {
		*width += fIcon->Bounds().Width() + 8.0f;
		float iconH = fIcon->Bounds().Height() + 4.0f;
		if (*height < iconH)
			*height = iconH;
	}
}

void IconMenuItem::DrawContent()
{
	BMenu* menu = Menu();
	if (menu == nullptr)
		return;

	BPoint loc = ContentLocation();
	if (fIcon != nullptr) {
		menu->PushState();
		menu->SetDrawingMode(B_OP_ALPHA);
		menu->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		float iconY = Frame().top + (Frame().Height() - fIcon->Bounds().Height()) / 2.0f;
		menu->DrawBitmap(fIcon, BPoint(loc.x, iconY));
		menu->PopState();

		menu->MovePenTo(loc.x + fIcon->Bounds().Width() + 8.0f, loc.y);
	}
	BMenuItem::DrawContent();
}
