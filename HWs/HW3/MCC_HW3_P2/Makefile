# Makefile for GPU Regex Matching with RAPIDS cuDF (System-Wide Install)

# --- Configuration ---
# Set the compiler to NVCC
CXX = nvcc

# Path to the system-wide Conda installation provided by the TA
CONDA_PREFIX = /usr/local/user_packages/miniforge3

# C++ Standard and Flags
CXXFLAGS = -std=c++17 -O3

# Executable name
TARGET = HW3_MCC_030402_400104801_GPU

# Source file
SRCS = main.cu

# --- Include and Library Paths ---
# Point to the headers and libraries inside the system-wide Conda environment
INC_PATHS = -I$(CONDA_PREFIX)/include
LIB_PATHS = -L$(CONDA_PREFIX)/lib

# GPU Architecture (NVIDIA T4 is Turing, sm_75)
ARCH_FLAG = -gencode arch=compute_75,code=sm_75

# Libraries to Link
# We need cudf, rmm (for memory management), and other dependencies
LIBS = -lcudf -lrmm -lcuda -larrow -larrow_cuda

# --- Build Rules ---
all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(ARCH_FLAG) $(INC_PATHS) $(LIB_PATHS) -o $(TARGET) $(SRCS) $(LIBS)
	@echo "Build complete. Executable is '$(TARGET)'"

clean:
	rm -f $(TARGET)
	@echo "Cleaned up build artifacts."

.PHONY: all clean