#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <Window.h>

class MainWindow : public BWindow {
public:
    MainWindow(BRect frame);
    virtual bool QuitRequested();
    virtual void MessageReceived(BMessage* message);

private:
    // Add any private members here
};

#endif // MAIN_WINDOW_H