# Makefile for Problem 2: Hash Pipeline
CC = gcc
CFLAGS = -Wall -O2 -pthread
LIBS = -lssl -lcrypto -lm -pthread

# --- macOS Specific Configuration ---
# Check the operating system. If it's Darwin (macOS), add Homebrew paths.
UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
	# For Apple Silicon (M1/M2/M3)
	ifneq ("$(wildcard /opt/homebrew/opt/openssl/include)","")
		CFLAGS += -I/opt/homebrew/opt/openssl/include
		LIBS += -L/opt/homebrew/opt/openssl/lib
	# For Intel Macs
	else ifneq ("$(wildcard /usr/local/opt/openssl/include)","")
		CFLAGS += -I/usr/local/opt/openssl/include
		LIBS += -L/usr/local/opt/openssl/lib
	endif
endif
# --- End of macOS Specific Configuration ---

# Target executable
TARGET = hash_pipeline

# Source files
SRCS = hash_pipeline.c

# Object files
OBJS = $(SRCS:.c=.o)

# Default target
all: $(TARGET)

# Build the executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LIBS)

# Compile source files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean all generated files
clean:
	rm -f $(OBJS) $(TARGET)
	rm -f input_*.txt output_*.txt
	rm -f hash_timing.txt
	rm -f *.png

# Generate test input files
generate_inputs:
	@echo "Generating test input files..."
	@python3 generate_inputs.py

# Run all tests using the correct script
test_all: clean all generate_inputs
	@echo "Running all hash pipeline tests..."
	@./test_p2.sh

# Analyze results
analyze:
	@echo "Analyzing results..."
	@python3 analyze_hash.py

# Full test and analysis
full_test: test_all analyze
	@echo "Complete test and analysis done!"

.PHONY: all clean generate_inputs test_all analyze full_test