# Simple Makefile for CLI library examples
CC = g++
CFLAGS = -std=c++14 -Iinclude -Wall -O2
LDFLAGS = -lz -lpthread

# Source files for the library
LIB_SOURCES = src/extendedcli.cpp src/basicnlpparser.cpp src/rbacpermissionmanager.cpp src/tracemanager.cpp src/sandboxmanager.cpp src/distributedmanager.cpp

# Object files for the library
LIB_OBJECTS = $(LIB_SOURCES:.cpp=.o)

# Example files
EXAMPLES = examples/extended_example.cpp

# Executable names
EXECUTABLES = $(EXAMPLES:.cpp=.exe)

all: $(EXECUTABLES)

# Compile library objects
%.o: %.cpp
	$(CC) $(CFLAGS) -c $< -o $@

# Compile examples
examples/%.exe: examples/%.cpp $(LIB_OBJECTS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

clean:
	rm -f $(LIB_OBJECTS) $(EXECUTABLES)

.PHONY: all clean