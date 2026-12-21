#include "TankaApp.h"
#include "SettingsManager.h"
#include "TankaWindow.h"

#include <Catalog.h>
#include <LocaleRoster.h>
#include <String.h>

TankaApp::TankaApp()
	: BApplication("application/x-vnd.Tanka"),
	  fWindow(nullptr)
{
	AppSettings settings;
	SettingsManager::Load(settings);

	BCatalog* catalog = BLocaleRoster::Default()->GetCatalog();
	if (catalog != nullptr) {
		if (settings.language == "en") {
			catalog->SetTo("x-vnd.Tanka", "en");
		} else if (settings.language == "pl") {
			catalog->SetTo("x-vnd.Tanka", "pl");
		} else {
			BMessage langs;
			if (BLocaleRoster::Default()->GetPreferredLanguages(&langs) == B_OK) {
				BString firstLang;
				if (langs.FindString("language", 0, &firstLang) == B_OK) {
					if (firstLang.StartsWith("pl"))
						catalog->SetTo("x-vnd.Tanka", "pl");
				}
			}
		}
	}
}

void TankaApp::ReadyToRun()
{
	fWindow = new TankaWindow();
	fWindow->Show();
}

void TankaApp::RefsReceived(BMessage* message)
{
	if (fWindow != nullptr)
		fWindow->PostMessage(message);
}
