#ifndef TANKA_APP_H
#define TANKA_APP_H

#include <Application.h>

class TankaWindow;

class TankaApp : public BApplication {
public:
	TankaApp();
	void ReadyToRun() override;
	void RefsReceived(BMessage* message) override;
	bool QuitRequested() override;

private:
	TankaWindow* fWindow;
};

#endif // TANKA_APP_H
