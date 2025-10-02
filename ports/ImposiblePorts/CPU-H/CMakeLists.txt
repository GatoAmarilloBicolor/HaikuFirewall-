cmake_minimum_required(VERSION 3.12)
project(CPU-H CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Source files for the GUI application
set(SOURCES
    main_gui.cpp
    MainWindow.cpp
    CPUView.cpp
    cpu_info_cli.cpp
    logger.cpp
    options.cpp
    util.cpp
    data.cpp
)

# Add include directories
include_directories(
    .
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Create the executable
add_executable(cpu-h ${SOURCES})

target_link_directories(cpu-h PUBLIC /boot/system/develop/lib)

# Link against Haiku libraries
target_link_libraries(cpu-h
    be
    app
    interface
    support
)

# Install the executable (optional)
install(TARGETS cpu-h DESTINATION bin)
