# Project Overview

This project is a basic firewall implemented in C++ for core logic and Python for logging and anomaly detection. Its primary goal is to filter network traffic based on user-defined rules, providing a foundational layer of network security. The firewall supports both Windows and Linux operating systems, with some platform-specific considerations for file system interactions.

**Key Features:**
*   **Rule Management:** Add, remove, clear, print, count, and search firewall rules.
*   **Traffic Filtering:** Block or allow traffic based on IP addresses, IP ranges, protocols, and ports.
*   **User Authentication:** Secure access to firewall management features using password hashing (SHA256) and hidden credential storage.
*   **Logging:** Records firewall events to a rotating log file (`firewall.log`).
*   **Anomaly Detection:** Utilizes machine learning (TF-IDF and K-Means clustering) to detect unusual patterns in firewall logs.

**Technologies Used:**
*   **C++:** For the main firewall application, rule processing, and user interface.
*   **Python:** For the `firewall_logger.py` script, handling logging and anomaly detection.
*   **OpenSSL:** For SHA256 password hashing in the C++ application.
*   **scikit-learn:** For TF-IDF vectorization and K-Means clustering in the Python logger.

**Architecture:**
The project follows a modular structure with separate directories for Linux and Windows specific implementations, although the core C++ and Python logic is largely shared.
*   `src/main.cpp`: Implements the firewall's core logic, rule management, and user authentication.
*   `src/firewall_logger.py`: Handles logging of firewall events and performs anomaly detection on the logs.
*   `docs/info.md`: Provides detailed documentation on code structure, packet handling, rule management, filtering, logging, and troubleshooting.

# Building and Running

## Prerequisites
*   **Operating System:** Windows 10/11, Linux/GNU based system (Ubuntu Recommended), or Haiku.
*   **Compiler:** GCC (for Linux and Windows via MSYS2/MinGW, and Haiku).
*   **Libraries:** OpenSSL development libraries (`-lssl -lcrypto`).
*   **Python Libraries:** `scikit-learn` (for `firewall_logger.py`).
*   **Haiku SDK:** For Haiku development, a properly configured Haiku SDK is required, including development headers and libraries. The current environment has shown persistent challenges in compiling Haiku applications, specifically with locating system headers and resolving API calls, suggesting an incomplete or misconfigured SDK setup.

## Building the C++ Firewall Application

Navigate to the project root directory in your terminal.

```bash
g++ -o firewall main.cpp -lssl -lcrypto
```

**Note for Windows:** If compiling on Windows, ensure you are using a compatible C++ compiler environment like MSYS2/MinGW with GCC. The `main.cpp` includes `<windows.h>` for platform-specific file operations.

### Haiku Based OS

The Haiku version includes a graphical user interface (GUI) and Deskbar (systray) integration.

```bash
g++ -I/boot/system/develop/headers/ -I/boot/system/develop/headers/os/storage -I/boot/system/develop/headers/os/app -I/boot/system/develop/headers/os/interface -I/boot/system/develop/headers/os/support Haiku/src/main.cpp Haiku/src/FirewallCore.cpp Haiku/src/FirewallGUI.cpp Haiku/src/FirewallAuth.cpp -o Haiku/firewall -lbe -lroot -lnetwork -lssl -lcrypto
```

**Note on Haiku Compilation:** During development, persistent issues were encountered with finding Haiku system headers (e.g., `app/AppDefs.h`, `interface/Deskbar.h`) and resolving `BDeskbar` API calls, even with explicit include paths. This suggests potential environment configuration challenges or specific SDK version requirements. The provided code for Haiku is designed to use native Haiku APIs for GUI, Deskbar integration, and file system operations, but its successful compilation is highly dependent on the development environment. The basic graphical interface for rule management and Deskbar integration has been implemented in code.

## Running the Firewall Application

### Linux Based OS
```bash
./firewall
```

### Windows Based OS
```bash
./firewall.exe
```

### Haiku Based OS
```bash
./Haiku/firewall
```

Upon first run, the Haiku application will prompt for username and password setup. Subsequent runs will require authentication. The GUI window will appear, and a Deskbar replicant will be added.

## Running the Python Logger (Anomaly Detection)

The `firewall_logger.py` script can be run independently to process existing logs and detect anomalies.

```bash
python src/firewall_logger.py
```

## Testing
The `README.md` suggests testing the firewall functionality by sending network traffic and observing filtering. No explicit automated test suite is provided.

# Development Conventions

## Coding Style
*   **C++:** The C++ code generally follows a clear, procedural style with functions for specific tasks (e.g., `addFirewallRule`, `printFirewallRules`). Standard library containers like `std::vector` and `std::string` are used.
*   **Python:** The Python code uses standard library logging and `scikit-learn` for machine learning tasks.

## Authentication
The C++ application implements a simple authentication system. Upon first run, it prompts the user to set up a username and password, which are then hashed using SHA256 and stored in a hidden file (`shadow/credentials.txt` on Windows, `.credentials.txt` on Linux). Subsequent runs require authentication against these stored credentials.

## Logging
The Python `firewall_logger.py` sets up a rotating file handler to manage `firewall.log`, ensuring logs don't grow indefinitely. It logs messages with different severity levels (INFO, WARNING, ERROR, CRITICAL).

## Contribution Guidelines
The `README.md` outlines a standard GitHub-based contribution workflow: forking, creating feature branches, making changes, testing, committing with descriptive messages, pushing to the fork, and opening a pull request. Adherence to the project's coding style and guidelines is requested.

## License
The project is licensed under the MIT License, allowing for modification and distribution.

# Plan de Escalado para un Firewall Nativo en Haiku

**Objetivo:** Desarrollar un firewall nativo para Haiku que opere a nivel de kernel, implemente inspección de estado y ofrezca una interfaz de usuario completa y robusta.

**Fase 1: Implementación del Núcleo del Firewall (Nivel de Kernel)**

1.  **Investigación de la API de Filtros de Red de Haiku:**
    *   **Acción:** Identificar y comprender las APIs del kernel de Haiku para el filtrado de paquetes de red (ej. `net_filter_module_info`, `add_packet_filter`, `remove_packet_filter`).
    *   **Acción:** Estudiar la estructura de `packet_filter_args` y cómo implementar la función de callback `filter_packet` para interceptar y procesar paquetes.
    *   **Acción:** Determinar el mecanismo para la comunicación entre el espacio de usuario y el módulo del kernel (típicamente a través de llamadas `ioctl` a un dispositivo de caracteres expuesto por el módulo del kernel).

2.  **Desarrollo del Módulo del Kernel del Firewall (`firewall_kmod`):**
    *   **Acción:** Crear un nuevo módulo del kernel (ej. `firewall_kmod.cpp`) que se registre como un filtro de red en el sistema.
    *   **Acción:** Implementar la función `filter_packet` para aplicar las reglas del firewall a los paquetes de red en tiempo real.
    *   **Acción:** Exponer un dispositivo de caracteres (ej. `/dev/firewall`) para permitir que la aplicación en espacio de usuario envíe comandos y reglas al módulo del kernel.

3.  **Adaptación de `FirewallCore` para la Comunicación con el Kernel:**
    *   **Acción:** Modificar la clase `FirewallCore` (en espacio de usuario) para abrir y comunicarse con el dispositivo `/dev/firewall` utilizando llamadas `ioctl`.
    *   **Acción:** Las funciones `AddFirewallRule`, `RemoveFirewallRule`, `ClearFirewallRules` y otras en `FirewallCore` ahora enviarán comandos y datos de reglas al módulo del kernel para su aplicación efectiva.

**Fase 2: Características Avanzadas del Firewall (Integración Kernel-Espacio de Usuario)**

1.  **Inspección de Estado (Stateful Inspection):**
    *   **Acción:** Dentro del módulo del kernel, implementar un mecanismo de seguimiento de conexiones (ej. una tabla hash) para mantener el estado de las conexiones de red activas.
    *   **Acción:** Modificar la función `filter_packet` para permitir que el tráfico de conexiones establecidas pase sin reevaluar todas las reglas, mejorando el rendimiento y la funcionalidad.
    *   **Acción:** Añadir tiempos de espera (timeouts) para los estados de conexión para limpiar entradas inactivas.

2.  **Persistencia de Reglas:**
    *   **Acción:** Implementar un mecanismo en `FirewallCore` para guardar y cargar las reglas del firewall desde un archivo de configuración persistente (ej. `/boot/home/config/settings/firewall_rules.conf`) para que las reglas se mantengan después de reiniciar el sistema.

3.  **Registro de Eventos del Kernel:**
    *   **Acción:** Modificar el módulo del kernel para registrar eventos de filtrado de paquetes (ej. paquetes bloqueados, conexiones establecidas) utilizando `dprintf` al log del kernel, o enviando mensajes de vuelta al espacio de usuario a través de un puerto o memoria compartida.
    *   **Acción:** Integrar este registro del kernel con el `firewall_logger.py` existente (o una versión en C++ más robusta) en espacio de usuario para un análisis y visualización centralizados.

4.  **Sintaxis de Reglas Mejorada:**
    *   **Acción:** Expandir la estructura `FirewallRule` para soportar criterios de filtrado más avanzados (ej. puertos de origen/destino, banderas TCP, tipos ICMP, nombres de interfaz de red).
    *   **Acción:** Actualizar la GUI para permitir a los usuarios definir y gestionar estas reglas más complejas.

**Fase 3: Interfaz de Usuario y Integración con el Sistema**

1.  **Refinamiento de la GUI:**
    *   **Acción:** Mejorar la `FirewallView` para ofrecer una interfaz más intuitiva para añadir, editar y eliminar reglas (ej. campos de entrada con validación, selectores de protocolo/puerto).
    *   **Acción:** Añadir una sección de estado a la GUI que muestre información relevante (ej. conexiones activas, recuento de paquetes bloqueados, estado del firewall).
    *   **Acción:** Integrar los resultados de la detección de anomalías (del logger) en la GUI para alertar visualmente al usuario.

2.  **Mejoras del Replicante del Deskbar:**
    *   **Acción:** Mejorar el replicante del Deskbar para mostrar un estado más detallado (ej. un icono que cambie de color según el estado activo/inactivo, o un tooltip con estadísticas básicas).
    *   **Acción:** Considerar añadir elementos de menú de acción rápida al replicante del Deskbar (ej. "Habilitar/Deshabilitar Firewall").

3.  **Integración con el Inicio del Sistema:**
    *   **Acción:** Implementar un mecanismo para cargar automáticamente el módulo del kernel del firewall y lanzar la aplicación en espacio de usuario al inicio del sistema (ej. utilizando un script de `UserBootscript` o un servicio de `launch_daemon`).

**Desafíos y Consideraciones:**

*   **Desarrollo del Kernel:** La programación a nivel de kernel es compleja y requiere un conocimiento profundo del sistema operativo, una gestión de memoria cuidadosa y técnicas de depuración especializadas.
*   **Seguridad:** Un firewall a nivel de kernel es un componente de seguridad crítico. Cualquier error puede comprometer la estabilidad del sistema o introducir vulnerabilidades de seguridad. Las pruebas rigurosas son esenciales.
*   **Evolución de la API de Haiku:** Las APIs de Haiku, especialmente las de nivel de kernel, pueden evolucionar. La compatibilidad entre diferentes versiones de Haiku debe ser una consideración.
*   **Depuración:** La depuración de módulos del kernel en Haiku puede ser un desafío.
*   **Permisos:** Manejo adecuado de los permisos de usuario para la gestión del firewall.