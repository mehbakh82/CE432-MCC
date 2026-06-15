# Makefile for Prime Number Checker
CC = gcc
CFLAGS = -Wall -O2 -pthread -lm
TARGET = prime_checker
SOURCE = prime_checker.c

# Default target
all: $(TARGET)

# Build the prime checker
$(TARGET): $(SOURCE)
	$(CC) $(SOURCE) -o $(TARGET) $(CFLAGS)

# Run with a custom number
run: $(TARGET)
	@echo "Running prime checker with default test cases..."
	./$(TARGET)

# Run with a specific number (usage: make test NUMBER=12345)
test: $(TARGET)
	@if [ -z "$(NUMBER)" ]; then \
		echo "Usage: make test NUMBER=<your_number>"; \
		echo "Example: make test NUMBER=1000000007"; \
	else \
		echo "Testing number $(NUMBER)..."; \
		./$(TARGET) $(NUMBER); \
	fi

# Run performance analysis with various number sizes
perf: $(TARGET)
	@echo "Running performance analysis..."
	@echo "Testing small prime (97)..."
	./$(TARGET) 97
	@echo "Testing medium prime (100003)..."
	./$(TARGET) 100003
	@echo "Testing large prime (1000000007)..."
	./$(TARGET) 1000000007

# [MODIFIED] Clean all generated files including the executable,
# result files, plot images, and the results directory.
clean:
	rm -f $(TARGET) prime_results.txt *.png test_q*.txt
	rm -rf results

# View results
view:
	@if [ -f prime_results.txt ]; then \
		cat prime_results.txt; \
	else \
		echo "No results file found. Run the program first."; \
	fi

# Help
help:
	@echo "Available targets:"
	@echo "  make all    - Build the prime checker"
	@echo "  make run    - Run with default test cases"
	@echo "  make test NUMBER=<n> - Test a specific number"
	@echo "  make perf   - Run performance analysis"
	@echo "  make clean  - Remove all generated executables and results"
	@echo "  make view   - Display results file"
	@echo "  make help   - Show this help message"

.PHONY: all run test perf clean view help