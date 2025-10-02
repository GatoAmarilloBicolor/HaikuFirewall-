# Makefile for Haiku Firewall (User-space App and Kernel Module)

# Compiler and flags
CXX := g++
CXXFLAGS := -std=c++11 -Wall -Werror -g -O0
# Include paths for Haiku APIs
INCLUDES := -I/boot/system/develop/headers/ -I/boot/system/develop/headers/os/storage -I/boot/system/develop/headers/os/app -I/boot/system/develop/headers/os/interface -I/boot/system/develop/headers/os/support -I/boot/system/develop/headers/private/kernel
# Libraries to link against
LIBS := -lbe -lroot -lnetwork -lssl -lcrypto

SRC_DIR := Haiku/src
OBJ_DIR := $(SRC_DIR)/obj
KMOD_OBJ_DIR := $(SRC_DIR)/kernel/obj

# Source files for the user-space application
APP_SRCS := $(SRC_DIR)/main.cpp $(SRC_DIR)/FirewallCore.cpp $(SRC_DIR)/FirewallGUI.cpp $(SRC_DIR)/FirewallAuth.cpp $(SRC_DIR)/FirewallLogger.cpp
# Object files (derived from source files)
APP_OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(OBJ_DIR)/%.o,$(APP_SRCS))
# Target executable name
APP_TARGET := Haiku/firewall

# Source file for the kernel module
KMOD_SRCS := $(SRC_DIR)/kernel/firewall_kmod.cpp
KMOD_TARGET := Haiku/kernel_module/firewall_kmod
KMOD_OBJ := $(patsubst $(SRC_DIR)/kernel/%.cpp,$(KMOD_OBJ_DIR)/%.o,$(KMOD_SRCS))

# Kernel specific flags
# We compile as C++ and link against the kernel export library
KMOD_CXXFLAGS := -nostdlib -fno-rtti -fno-exceptions -Wno-multichar -I/boot/system/develop/headers/private/kernel/
KMOD_LDFLAGS := -Wl,-nostart

# Default target
all: dirs app kernel

dirs:
	@mkdir -p $(OBJ_DIR)
	@mkdir -p $(KMOD_OBJ_DIR)
	@mkdir -p Haiku/kernel_module

app: $(APP_TARGET)

kernel: $(KMOD_TARGET)

# Rule to link the executable
$(APP_TARGET): $(APP_OBJS)
	$(CXX) $(CXXFLAGS) $(INCLUDES) -o $(APP_TARGET) $(APP_OBJS) $(LIBS)
	@echo "Firewall executable created at $(APP_TARGET)"

# Rule to compile kernel module
$(KMOD_TARGET): $(KMOD_OBJ)
	$(CXX) $(CXXFLAGS) $(KMOD_CXXFLAGS) -fPIC -shared -nostdlib -nodefaultlibs -Wl,--version-script=/boot/system/develop/etc/kernel.ldscript -o $(KMOD_TARGET) $(KMOD_OBJ)
	@echo "Firewall kernel module created at $(KMOD_TARGET)"

# Rule to compile user-space source files into object files
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# Rule to compile kernel module source files into object files
$(KMOD_OBJ_DIR)/%.o: $(SRC_DIR)/kernel/%.cpp
	$(CXX) $(CXXFLAGS) $(KMOD_CXXFLAGS) $(INCLUDES) -c $< -o $@

# Clean up build files
clean:
	rm -f $(APP_OBJS) $(APP_TARGET) $(KMOD_OBJ) $(KMOD_TARGET)
	@rm -rf $(OBJ_DIR) $(KMOD_OBJ_DIR) Haiku/kernel_module
	@echo "Cleaned up build files."

.PHONY: all app kernel clean
