#include "TankaApp.h"
#include "TankaWindow.h"

TankaApp::TankaApp()
	: BApplication("application/x-vnd.Tanka")
{
}

void TankaApp::ReadyToRun()
{
	(new TankaWindow())->Show();
}
