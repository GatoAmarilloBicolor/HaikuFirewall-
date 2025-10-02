# Haiku Firewall User Manual (English)

This manual describes how to use the Haiku Firewall application, including its command-line interface (CLI) and graphical user interface (GUI).

## 1. Running the Application

**Note on Compilation:** This application requires a properly configured Haiku development environment to compile. If you encounter compilation errors, please ensure your Haiku SDK and build tools are correctly set up.

**Current Kernel Module Status:** The kernel module (`firewall_kmod`) is currently under development and does not compile successfully due to unresolved header inclusion issues. Therefore, the "Activate Module" and "Deactivate Module" functions in the GUI will not interact with a functional kernel module, and the firewall's core filtering logic remains in user-space.

Assuming successful compilation of the user-space application, you can run it from your terminal:

```bash
/boot/home/src/firewall/Haiku/firewall
```

Upon first run, you will be prompted to set up a username and password for authentication. These credentials will be stored securely in a hidden file within your user settings directory.

## 2. Authentication

Before accessing the firewall's features, you must authenticate. The application will prompt you for the username and password you set up during the first run.

## 3. Command-Line Interface (CLI)

After successful authentication, the firewall presents a main menu in the terminal:

```
=======================
Firewall Menu
=======================
1. Add Firewall Rule
2. Remove Firewall Rule
3. Clear All Firewall Rules
4. Print Firewall Rules
5. Count Firewall Rules
6. Search Firewall Rule
7. Block/Allow Traffic
8. Exit
=======================
```

### Menu Options:

*   **1. Add Firewall Rule:** Allows you to add a new rule by specifying an IP address and whether to allow or block traffic from it.
*   **2. Remove Firewall Rule:** Removes an existing rule based on the IP address.
*   **3. Clear All Firewall Rules:** Deletes all currently defined firewall rules.
*   **4. Print Firewall Rules:** Displays all active firewall rules in the terminal and updates the GUI window.
*   **5. Count Firewall Rules:** Shows the total number of active firewall rules.
*   **6. Search Firewall Rule:** Searches for a specific rule by IP address.
*   **7. Block/Allow Traffic (Submenu):** Provides advanced options for managing traffic:
    *   **1. Block All Traffic:** Blocks all incoming and outgoing network traffic.
    *   **2. Allow All Traffic:** Allows all incoming and outgoing network traffic.
    *   **3. Block Traffic by IP Range:** Blocks traffic from a specified range of IP addresses.
    *   **4. Allow Traffic by IP Range:** Allows traffic from a specified range of IP addresses.
    *   **5. Block Traffic by Protocol:** Blocks traffic for a specific protocol (e.g., TCP, UDP).
    *   **6. Allow Traffic by Protocol:** Allows traffic for a specific protocol.
    *   **7. Block Traffic by Port:** Blocks traffic on a specific port number.
    *   **8. Allow Traffic by Port:** Allows traffic on a specific port number.
    *   **9. Go Back to Main Menu:** Returns to the main firewall menu.
*   **8. Exit:** Exits the firewall application.

## 4. Graphical User Interface (GUI)

When the application starts, a Haiku window titled "Haiku Firewall" will appear. This window provides a visual representation of the currently active firewall rules.

### GUI Elements:

*   **Menu Bar:**
    *   **File -> Edit Credentials...:** Opens a window to change your username and password.
    *   **File -> Settings...:** Opens the Firewall Settings window.
    *   **File -> Quit:** Exits the application.
    *   **Help -> About...:** Displays information about the application.
*   **Tabs:**
    *   **Rules:** Displays a list of firewall rules, showing the type, value, and action (Allow/Block) for each rule. You can add, remove, and clear rules using the controls below the list.
    *   **Log:** Displays real-time log messages from the firewall application.

### Deskbar Replicant:

An icon (🛡) will appear in your Haiku Deskbar. This replicant provides quick access to the firewall's main functions:

*   **Left-click:** Toggles the visibility of the main firewall window.
*   **Right-click:** Opens a context menu with the following options:
    *   **Show/Hide:** Toggles the visibility of the main firewall window.
    *   **Activate Module:** Attempts to activate the kernel firewall module. (Currently a placeholder, as the kernel module is not functional).
    *   **Deactivate Module:** Attempts to deactivate the kernel firewall module. (Currently a placeholder, as the kernel module is not functional).
    *   **Exit:** Quits the firewall application.

    The small circle in the corner of the Deskbar icon indicates the status of the kernel module:
    *   **Green:** Module is considered active.
    *   **Red:** Module is considered inactive.

### Firewall Settings Window:

Accessible from `File -> Settings...` in the main window's menu bar.

*   **Enable Verbose Logging (Debug):** A checkbox to toggle the verbosity of the application's logging. When enabled, `DEBUG` level messages will be shown in the Log tab and console. When disabled, only `INFO` level messages and above will be shown.
*   **Apply Button:** Applies the changes made in the settings window.

## 5. Logging and Anomaly Detection

The firewall integrates with a C++-based logger (`FirewallLogger`) that records events. These logs are displayed in the "Log" tab of the GUI and also printed to the console. The verbosity of the logging can be controlled via the Settings window.

**Note:** The Python-based `firewall_logger.py` script is a separate component for offline log analysis and anomaly detection. Refer to its documentation for more details on its usage.
