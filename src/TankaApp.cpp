#include "TankaApp.h"
#include "SettingsManager.h"
#include "TankaWindow.h"

#include <Catalog.h>
#include <LocaleRoster.h>

TankaApp::TankaApp()
	: BApplication("application/x-vnd.Tanka")
{
	AppSettings settings;
	SettingsManager::Load(settings);

	BCatalog* catalog = BLocaleRoster::Default()->GetCatalog();
	if (catalog != nullptr) {
		if (settings.language == "en")
			catalog->SetTo("x-vnd.Tanka", "en");
		else if (settings.language == "pl")
			catalog->SetTo("x-vnd.Tanka", "pl");
	}
}

void TankaApp::ReadyToRun()
{
	TankaWindow* window = new TankaWindow();
	window->Show();
}
