#include <Application.h>
#include "MainWindow.h"
#include "AppConstants.h"

const char* kSignature = "application/x-vnd.cpu-h";

class CPUHApp : public BApplication {
public:
    CPUHApp();
    virtual void ReadyToRun();

private:
    MainWindow* fMainWindow;
};

CPUHApp::CPUHApp()
    : BApplication(kSignature)
{
    fMainWindow = new MainWindow(BRect(100, 100, 800, 600));
}

void CPUHApp::ReadyToRun()
{
    fMainWindow->Show();
}

int main()
{
    CPUHApp* app = new CPUHApp();
    app->Run();
    delete app;
    return 0;
}
