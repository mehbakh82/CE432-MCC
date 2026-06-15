# Makefile for the High-Performance Regex Matching program

# --- Configuration ---
# Compiler
CXX = g++

# C++ Standard
CXXFLAGS = -std=c++17 -O3 -Wall -Wextra -pthread

# Executable name (Using the ID you provided)
TARGET = HW3_MCC_030402_400104801

# Source file
SRCS = main.cpp

# --- Library Paths (IMPORTANT for macOS) ---
# For standard Linux installations (like Ubuntu with `apt install libhyperscan-dev`)
INC_PATHS =
LIB_PATHS =

# For macOS with Homebrew on Apple Silicon (M1/M2/etc.)
# This is your configuration.
INC_PATHS = -I/opt/homebrew/include
LIB_PATHS = -L/opt/homebrew/lib

# For macOS with Homebrew on an Intel Mac
# Uncomment these lines if you are on an Intel Mac
# INC_PATHS = -I/usr/local/include
# LIB_PATHS = -L/usr/local/lib

# --- Libraries to Link ---
# The Vectorscan package on Homebrew for Apple Silicon installs a library
# named 'libhs.a' to be a drop-in replacement for Hyperscan.
# Therefore, the correct flag is -lhs.
LIBS = -lhs

# --- Build Rules ---
all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(INC_PATHS) $(LIB_PATHS) -o $(TARGET) $(SRCS) $(LIBS)
	@echo "Build complete. Executable is '$(TARGET)'"

clean:
	rm -f $(TARGET)
	@echo "Cleaned up build artifacts."

# Convenience rule to run tests
run: all
	@echo "Running tests..."
	./run.sh

.PHONY: all clean run

