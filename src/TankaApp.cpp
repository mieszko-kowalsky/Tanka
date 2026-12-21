#include "TankaApp.h"
#include "SettingsManager.h"
#include "TankaWindow.h"

#include <Catalog.h>
#include <Directory.h>
#include <FindDirectory.h>
#include <LocaleRoster.h>
#include <Path.h>
#include <String.h>
#include <algorithm>
#include <cstdio>
#include <ctime>
#include <dirent.h>
#include <string>
#include <vector>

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

bool TankaApp::QuitRequested()
{
	bool ok = BApplication::QuitRequested();
	if (ok) {
		AppSettings settings;
		SettingsManager::Load(settings);
		if (settings.autoBackup) {
			BPath settingsPath;
			if (find_directory(B_USER_SETTINGS_DIRECTORY, &settingsPath) == B_OK) {
				settingsPath.Append("Tanka");
				std::string baseDir = settingsPath.Path();
				std::string dbPath = baseDir + "/tanka.db";
				std::string bkpDir = baseDir + "/backups";
				create_directory(bkpDir.c_str(), 0755);

				time_t now = time(nullptr);
				struct tm tmInfo;
				localtime_r(&now, &tmInfo);
				char stamp[40];
				strftime(stamp, sizeof(stamp), "tanka_%Y-%m-%d_%H-%M-%S.db", &tmInfo);
				std::string dstPath = bkpDir + "/" + stamp;

				FILE* src = fopen(dbPath.c_str(), "rb");
				if (src != nullptr) {
					FILE* dst = fopen(dstPath.c_str(), "wb");
					if (dst != nullptr) {
						char buf[16384];
						size_t n = 0;
						while ((n = fread(buf, 1, sizeof(buf), src)) > 0)
							fwrite(buf, 1, n, dst);
						fclose(dst);
					}
					fclose(src);
				}

				DIR* dir = opendir(bkpDir.c_str());
				if (dir != nullptr) {
					std::vector<std::string> files;
					struct dirent* ent = nullptr;
					while ((ent = readdir(dir)) != nullptr) {
						std::string fn(ent->d_name);
						if (fn.rfind("tanka_", 0) == 0 && fn.size() > 3 && fn.substr(fn.size() - 3) == ".db")
							files.push_back(bkpDir + "/" + fn);
					}
					closedir(dir);
					std::sort(files.begin(), files.end());
					while (files.size() > 5) {
						remove(files.front().c_str());
						files.erase(files.begin());
					}
				}
			}
		}
	}
	return ok;
}
