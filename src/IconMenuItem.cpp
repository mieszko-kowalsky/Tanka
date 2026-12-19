#include "IconMenuItem.h"

#include <Bitmap.h>
#include <Menu.h>

static const float kIconSize = 16.0f;
static const float kIconPadding = 6.0f;

IconMenuItem::IconMenuItem(const char* label, BMessage* message, BBitmap* icon,
	char shortcut, uint32 modifiers)
	: BMenuItem(label, message, shortcut, modifiers),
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
		*width += kIconSize + kIconPadding;
		if (*height < kIconSize + 2.0f)
			*height = kIconSize + 2.0f;
	}
}

void IconMenuItem::DrawContent()
{
	BMenu* menu = Menu();
	if (menu == nullptr)
		return;

	BPoint loc = ContentLocation();

	if (fIcon != nullptr) {
		BRect frame = Frame();
		float iconY = frame.top + (frame.Height() - kIconSize) / 2.0f;
		menu->SetDrawingMode(B_OP_ALPHA);
		menu->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		menu->DrawBitmap(fIcon, BRect(0, 0, fIcon->Bounds().Width(), fIcon->Bounds().Height()),
			BRect(loc.x, iconY, loc.x + kIconSize - 1.0f, iconY + kIconSize - 1.0f));
		menu->SetDrawingMode(B_OP_COPY);

		menu->MovePenTo(loc.x + kIconSize + kIconPadding, loc.y);
	}

	BMenuItem::DrawContent();
}
