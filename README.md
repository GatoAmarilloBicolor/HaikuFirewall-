# 🔥 Basic Firewall Project

This repository contains my attempt at developing a firewall. The goal of this project is to create a functional firewall that can filter network traffic based on predefined rules.

## Project Overview

*   `src/main.cpp`: The main source code file for the firewall program (Linux/Windows CLI).
*   `Haiku/src/main.cpp`: The main source code file for the Haiku GUI firewall application.
*   `docs/info.md`: A README file that explains code structure and troubleshooting.
*   `README.md`: This documentation file explaining the project.

## Key Features

*   **Rule Management:** Add, remove, clear, print, count, and search firewall rules.
*   **Traffic Filtering:** Block or allow traffic based on IP addresses, IP ranges, protocols, and ports (user-space implementation).
*   **User Authentication:** Secure access to firewall management features using password hashing (SHA256) and hidden credential storage.
*   **Logging:** Records firewall events to a rotating log, displayed in the GUI and console. Configurable verbosity.
*   **Anomaly Detection:** (Python script) Utilizes machine learning (TF-IDF and K-Means clustering) to detect unusual patterns in firewall logs.
*   **Haiku GUI:** Native graphical interface with Deskbar integration for quick status and control.

## Current Status & Limitations

*   **User-space Application:** The core firewall logic and GUI are functional in user-space.
*   **Kernel Module (`firewall_kmod`):** The kernel module is currently under development and **does not compile successfully** due to unresolved header inclusion issues (`fatal error: net/if_filter.h: No such file or directory`). Therefore, the "Activate Module" and "Deactivate Module" functions in the GUI are placeholders and do not interact with a functional kernel module. The firewall's core filtering logic remains in user-space.

## Building and Running

### Prerequisites

*   **Operating System:** Haiku (recommended for GUI), Windows 10/11, or Linux/GNU based system.
*   **Compiler:** GCC (for Linux and Windows via MSYS2/MinGW, and Haiku).
*   **Libraries:** OpenSSL development libraries (`-lssl -lcrypto`).
*   **Python Libraries:** `scikit-learn` (for `src/firewall_logger.py`).

### Building the Haiku C++ Firewall Application

Navigate to the project root directory in your terminal.

```bash
g++ -I/boot/system/develop/headers/ -I/boot/system/develop/headers/os/storage -I/boot/system/develop/headers/os/app -I/boot/system/develop/headers/os/interface -I/boot/system/develop/headers/os/support Haiku/src/main.cpp Haiku/src/FirewallCore.cpp Haiku/src/FirewallGUI.cpp Haiku/src/FirewallAuth.cpp Haiku/src/FirewallLogger.cpp -o Haiku/firewall -lbe -lroot -lnetwork -lssl -lcrypto
```

### Building the Linux/Windows C++ Firewall Application

Navigate to the project root directory in your terminal.

```bash
g++ -o src/firewall src/main.cpp -lssl -lcrypto
```

### Running the Firewall Application

#### Haiku Based OS

```bash
./Haiku/firewall
```

Upon first run, the Haiku application will prompt for username and password setup. Subsequent runs will require authentication. The GUI window will appear, and a Deskbar replicant will be added.

#### Linux Based OS

```bash
./src/firewall
```

#### Windows Based OS

```bash
./src/firewall.exe
```

### Running the Python Logger (Anomaly Detection)

The `src/firewall_logger.py` script can be run independently to process existing logs and detect anomalies.

```bash
python src/firewall_logger.py
```

## Haiku GUI Tutorial

### Main Window

When the application starts, a Haiku window titled "Haiku Firewall" will appear.

*   **Menu Bar:**
    *   **File -> Edit Credentials...:** Opens a window to change your username and password.
    *   **File -> Settings...:** Opens the Firewall Settings window.
    *   **File -> Quit:** Exits the application.
    *   **Help -> About...:** Displays information about the application.
*   **Tabs:**
    *   **Rules:** Displays a list of firewall rules. You can add, remove, and clear rules using the controls below the list.
    *   **Log:** Displays real-time log messages from the firewall application.

### Deskbar Replicant

An icon (🛡) will appear in your Haiku Deskbar. This replicant provides quick access to the firewall's main functions:

*   **Left-click:** Toggles the visibility of the main firewall window.
*   **Right-click:** Opens a context menu with the following options:
    *   **Show/Hide:** Toggles the visibility of the main firewall window.
    *   **Activate Module:** Attempts to activate the kernel firewall module. (Currently a placeholder).
    *   **Deactivate Module:** Attempts to deactivate the kernel firewall module. (Currently a placeholder).
    *   **Exit:** Quits the firewall application.

    The small circle in the corner of the Deskbar icon indicates the status of the kernel module:
    *   **Green:** Module is considered active.
    *   **Red:** Module is considered inactive.

### Firewall Settings Window

Accessible from `File -> Settings...` in the main window's menu bar.

*   **Enable Verbose Logging (Debug):** A checkbox to toggle the verbosity of the application's logging. When enabled, `DEBUG` level messages will be shown in the Log tab and console. When disabled, only `INFO` level messages and above will be shown.
*   **Apply Button:** Applies the changes made in the settings window.

## Contribution

If you would like to contribute to this firewall project, you can follow these steps:

*   🔀 Fork this repository.
*   🌿 Create a new branch for your changes:
    ```bash
    git checkout -b feature/your-feature
    ```
*   🔧 Make the necessary changes and additions to the code.
*   🧪 Test your changes to ensure they work correctly.
*   💾 Commit your changes with descriptive commit messages:
    ```bash
    git commit -m "Add feature X"
    ```
*   🔀 Push your changes to your forked repository:
    ```bash
    git push origin feature/your-feature
    ```
*   🔀 Open a pull request on the original repository to merge your changes.

Please make sure to adhere to the project's coding style and guidelines.

## License

This project is licensed under the [MIT License](LICENSE). Feel free to modify and distribute the code according to the terms of the license.