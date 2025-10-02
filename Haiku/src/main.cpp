#include <iostream>
#include <string>

#include "FirewallAuth.h"
#include "FirewallGUI.h"
#include "FirewallLogger.h"

int main() {
    FirewallApp* app = new FirewallApp();
    app->Run();

    return 0;
}
