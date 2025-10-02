# Makefile for the Haiku Firewall Kernel Module

MODULE_NAME = firewall_kmod
SRCS = firewall_kmod.cpp
OBJS = $(SRCS:.cpp=.o)
TARGET = $(MODULE_NAME)

# Haiku kernel headers and libraries
HAIKU_HEADERS = /boot/system/develop/headers
HAIKU_PRIVATE_HEADERS = /boot/system/develop/headers/private/kernel
HAIKU_LIB = /boot/system/develop/lib

# Compiler flags
CXXFLAGS = -g -Wall -Werror
# Include paths for kernel headers
CXXFLAGS += -I$(HAIKU_HEADERS) -I$(HAIKU_PRIVATE_HEADERS)

# Linker flags (for kernel modules, usually minimal)
LDFLAGS = -L$(HAIKU_LIB)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $(OBJS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)
