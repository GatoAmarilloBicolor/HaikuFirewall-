# Project Overview

CPU-X is a free and open-source system profiling and monitoring application designed for GNU/Linux and FreeBSD. It gathers comprehensive information on the CPU, motherboard, and other system components. The application is written in C++ and utilizes the CMake build system. It offers both a graphical user interface (GUI) powered by GTK and a text-based user interface (TUI) using NCurses, in addition to a command-line dump mode for quick summaries.

# Building and Running

This project uses CMake for its build system.

## Build Instructions

To build CPU-X manually, follow these steps:

1.  **Create a build directory:**
    ```bash
    mkdir build
    cd build
    ```
2.  **Configure the project with CMake:**
    ```bash
    cmake ..
    ```
    (You can specify build options here, e.g., `cmake -DWITH_GTK=OFF ..` to disable GTK support).
3.  **Compile the project:**
    ```bash
    cmake --build .
    ```
4.  **Install (optional):**
    ```bash
    sudo cmake --install .
    ```

## Running the Application

After building, you can run CPU-X in various modes:

*   **Graphical User Interface (GUI):**
    ```bash
    ./cpu-x --gtk
    # or simply
    ./cpu-x
    ```
*   **Text-based User Interface (TUI):
    ```bash
    ./cpu-x --ncurses
    ```
*   **Dump Mode (command-line summary):**
    ```bash
    ./cpu-x --dump
    ```

For more detailed information, especially regarding certain hardware aspects, you might need to start the CPU-X daemon, which requires root privileges and uses Polkit for escalation.

# Development Conventions

## Language and Build System

*   **Language:** C++17
*   **Build System:** CMake (version 3.12 or newer)

## Code Structure

The `src` directory is organized into the following main components:

*   **`src/core`**: Contains the core logic for gathering system data, including benchmarks, databases, and interfaces with libraries like `libcpuid`, `libopencl`, `libopengl`, `libpci`, `libsystem`, and `libvulkan`.
*   **`src/core/bandwidth` & `src/core/dmidecode`**: External projects integrated into CPU-X.
*   **`src/daemon`**: Implements the CPU-X daemon, responsible for operations requiring elevated privileges.
*   **`src/ui`**: Houses the user interface implementations, specifically for GTK (`gtk.cpp`, `gtk.hpp`) and NCurses (`ncurses.cpp`, `ncurses.hpp`).

## Coding Style and Quality

The `CMakeLists.txt` indicates a focus on code quality with various compiler flags enabled for warnings (`-Wall -Wextra -Wuninitialized -Wformat -Wformat-security -Wpedantic`).

## Internationalization

CPU-X supports internationalization through Gettext, with translation files located in the `po/` directory.

## Testing

The project includes a `tests/` directory and uses `enable_testing()` in CMake. When making changes, it's recommended to verify them across all UI modes:

```bash
cpu-x -Dv
cpu-x -Nv
cpu-x -Gv
```

## Contributing

Contributions are welcome and detailed in `CONTRIBUTING.md`. This includes:

*   **Translation:** Via the Weblate platform.
*   **Database Updates:** Adding new CPU information to `src/core/databases.h`.
*   **Development:** Guidelines for modifying source code, adding new labels (requiring changes in `data.hpp`, `core.cpp`, `data.cpp`, and potentially UI files), and adding new options (involving `options.hpp`, `main.cpp`, `gschema.xml`, UI files, and `gtk.cpp`).

# Haiku Native Port Plan (CPU-H)

`Plan:` `{Obj:PortCPU-X2HaikuNatvApp(H=Haiku),Act:Ph1CPUCLI#a1b2⇒Ph2SysCLI#c3d4⇒Ph3GUICPU#e5f6⇒Ph4GUIFull#g7h8⇒Ph5DumpRefine#i9j0,Goal:SysProfTool(NoGPU,Fast/Stable,Natv),Mind:∞Opt∧Adpt}`

`Paso1:CPUCLI(Usable:CLI_CPU_Info)#k1l2`
`Act:DataAcq(KernKit:get_cpu_info/sys_info)∧Output(BStr/BFile:DumpModeCLI)∧Build(Jam/CMakeCompat)`
`Goal:AprobPh1#m3n4`

`Paso2:SysCLI(Usable:CLI_Sys_Info)#o1p2`
`Act:DataAcq(KernKit:get_system_info/sys_info)∧Output(BStr/BFile:DumpModeCLI)∧Build(Jam/CMakeCompat)`
`Goal:AprobPh2#q3r4`

`Paso3:GUICPU(Usable:GUI_CPU_Info)#s1t2`
`Act:UI(IntKit:BWindow/BTabView/BView/BTextView)∧DataAcq(KernKit:get_cpu_info/sys_info)∧Build(Jam/CMakeCompat)`
`Goal:AprobPh3#u3v4`

`Paso4:GUIFull(Usable:GUI_Full_Sys_Info)#w1x2`
`Act:UI(IntKit:BWindow/BTabView/BView/BTextView)∧DataAcq(KernKit:get_system_info/sys_info/get_image_info)∧Build(Jam/CMakeCompat)`
`Goal:AprobPh4#y3z4`

`Paso5:DumpRefine(Usable:GUI_Full_Sys_Info_Dump)#a5b6`
`Act:UI(IntKit:BMenu:Dump)∧Output(BFile:CSV/JSON)∧Build(Jam/CMakeCompat)`
`Goal:AprobPh5#c7d8`

## Current Status

`Paso1:CPUCLI#k1l2` `Estado:Completado#u1v2` `∧` `Validado#w3x4`.
`Detalle:` `Implementacion#y5z6` `cpu_info_cli.cpp` `Exitosa#a7b8`. `Compilacion#c9d0` `ConMakefileHaiku#e1f2` `Exitosa#g3h4`. `Ejecucion#i5j6` `OutputCorrecto#k7l8` `(CPU_Count/Active_Time/Enabled/Current_Frequency)#m9n0`.
`Goal:AprobacionPaso1#o1p2`.

`Paso2:SysCLI#o1p2` `Estado:Completado#u1v2` `∧` `Validado#w3x4`.
`Detalle:` `Implementacion#y5z6` `cpu_info_cli.cpp` `Extendida#a7b8` `ConSysInfo#c9d0` `∧` `FormatoCifras#e1f2`. `Compilacion#g3h4` `Exitosa#i5j6`. `Ejecucion#k7l8` `OutputCorrecto#m9n0` `(Boot_Time/Kernel_Info/Memory_Info/Resource_Info/CPU_Info_Formatted)#o1p2`.
`Goal:AprobacionPaso2#q3r4`.