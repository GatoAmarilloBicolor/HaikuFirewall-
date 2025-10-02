# Haiku Firewall - Haiku Specifics

This document outlines the Haiku-specific implementation details and build instructions for the Firewall project.

## Project Overview

The core firewall logic remains the same as the Linux version, but the application has been adapted to integrate with the Haiku operating system's graphical user interface (GUI) and file system APIs. The authentication mechanism has been updated to use Haiku's `BFile` and `BPath` for credential management.

## Haiku API Integration

### GUI
A basic Haiku GUI has been implemented to display the firewall rules. This includes:
*   `FirewallApp`: A `BApplication` subclass to manage the application lifecycle.
*   `FirewallWindow`: A `BWindow` subclass to host the firewall's GUI elements.
*   `FirewallView`: A `BView` subclass responsible for drawing the firewall rules within the window.

When the "Print Firewall Rules" option is selected from the console menu, a message (`kMsgPrintRules`) is sent to the `FirewallWindow` to update the `FirewallView` with the current set of rules.

### Authentication
The `authenticate` function has been modified to use Haiku's file system APIs:
*   `find_directory(B_USER_SETTINGS_DIRECTORY, &path)` is used to locate the user's settings directory.
*   A hidden directory named `firewall_credentials` is created within the settings directory using `create_directory` with owner-only permissions (`0700`).
*   The credentials file (`.credentials.txt`) is stored within this hidden directory.
*   `BFile` is used for reading and writing credentials, and `BFile::SetPermissions(0600)` is used to set owner-only read/write permissions for the credentials file.

## Building for Haiku

To build the Haiku Firewall application, you will need the Haiku build environment set up.

1.  **Navigate to the Haiku source directory:**
    ```bash
    cd /boot/home/src/firewall/Haiku/src
    ```

2.  **Compile the application using `g++`:**
    ```bash
    g++ -o firewall main.cpp -lbe -lroot -lnetwork -lssl -lcrypto
    ```
    *   `-lbe`: Links against the Haiku BeAPI library.
    *   `-lroot`: Links against the Haiku Root Kit library.
    *   `-lnetwork`: Links against the Haiku Network Kit library (if network-specific functions are added later).
    *   `-lssl -lcrypto`: Links against OpenSSL for password hashing.

## Running the Haiku Firewall

After successful compilation, you can run the application from the terminal:

```bash
./firewall
```

The application will launch a Haiku window displaying the firewall rules, and the console will remain active for menu interactions.