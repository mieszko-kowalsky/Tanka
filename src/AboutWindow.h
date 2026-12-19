#ifndef ABOUT_WINDOW_H
#define ABOUT_WINDOW_H

#include <Window.h>

class AboutWindow : public BWindow {
public:
	AboutWindow();
	void MessageReceived(BMessage* msg) override;
};

#endif // ABOUT_WINDOW_H
