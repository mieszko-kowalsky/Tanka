#include "AboutWindow.h"
#include "VectorIcons.h"

#include <AppFileInfo.h>
#include <Application.h>
#include <Bitmap.h>
#include <Button.h>
#include <Catalog.h>
#include <File.h>
#include <LayoutBuilder.h>
#include <Roster.h>
#include <StringView.h>
#include <View.h>

#undef B_TRANSLATION_CONTEXT
#define B_TRANSLATION_CONTEXT "AboutWindow"

class IconBannerView : public BView {
public:
	IconBannerView(BBitmap* icon)
		: BView("icon_view", B_WILL_DRAW),
		  fIcon(icon)
	{
		SetExplicitMinSize(BSize(72, 72));
		SetExplicitMaxSize(BSize(72, 72));
		SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	}

	~IconBannerView() override
	{
		delete fIcon;
	}

	void Draw(BRect updateRect) override
	{
		if (fIcon != nullptr) {
			SetDrawingMode(B_OP_ALPHA);
			SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
			DrawBitmap(fIcon, BRect(0, 0, fIcon->Bounds().Width(), fIcon->Bounds().Height()),
				BRect(4, 4, 67, 67));
		}
	}

private:
	BBitmap* fIcon;
};

AboutWindow::AboutWindow()
	: BWindow(BRect(260, 220, 640, 410), B_TRANSLATE("About Tanka"),
		B_TITLED_WINDOW_LOOK, B_MODAL_APP_WINDOW_FEEL,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS)
{
	BBitmap* appIcon = new BBitmap(BRect(0, 0, 63, 63), B_RGBA32);
	bool loaded = false;

	app_info info;
	if (be_app->GetAppInfo(&info) == B_OK) {
		BFile file(&info.ref, B_READ_ONLY);
		BAppFileInfo appInfo(&file);
		if (appInfo.InitCheck() == B_OK && appInfo.GetIcon(appIcon, B_LARGE_ICON) == B_OK)
			loaded = true;
	}

	if (!loaded) {
		delete appIcon;
		appIcon = VectorIcons::Create(VICON_NEW_NOTE, 64);
	}

	IconBannerView* iconView = new IconBannerView(appIcon);

	BStringView* titleView = new BStringView("title", "Tanka");
	BFont titleFont(be_bold_font);
	titleFont.SetSize(be_plain_font->Size() * 1.5f);
	titleView->SetFont(&titleFont);

	BStringView* verView = new BStringView("ver", B_TRANSLATE("Version 1.1"));
	BFont verFont(be_bold_font);
	verView->SetFont(&verFont);

	BStringView* descView = new BStringView("desc",
		B_TRANSLATE("Native Markdown notebook for Haiku (SQLite FTS5)"));
	BStringView* authorView = new BStringView("author",
		B_TRANSLATE("Author: Mieszko Kowalsky <mieszko.kowalsky@gmail.com>"));
	BStringView* dbView = new BStringView("db",
		B_TRANSLATE("Database: ~/config/settings/Tanka/tanka.db"));

	BButton* okBtn = new BButton("ok", B_TRANSLATE("Close"), new BMessage(B_QUIT_REQUESTED));
	okBtn->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 12)
		.SetInsets(16)
		.AddGroup(B_HORIZONTAL, 14)
			.Add(iconView)
			.AddGroup(B_VERTICAL, 4)
				.Add(titleView)
				.Add(verView)
				.AddStrut(4)
				.Add(descView)
				.Add(authorView)
				.Add(dbView)
			.End()
		.End()
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(okBtn)
		.End();
}

void AboutWindow::MessageReceived(BMessage* msg)
{
	BWindow::MessageReceived(msg);
}
