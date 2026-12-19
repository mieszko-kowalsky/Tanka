#ifndef TANKA_APP_H
#define TANKA_APP_H

#include <Application.h>

class TankaApp : public BApplication {
public:
	TankaApp();
	void ReadyToRun() override;
};

#endif // TANKA_APP_H
