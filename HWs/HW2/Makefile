# Compiler and flags
CC = gcc
CFLAGS = -Wall -Wextra -O2 -pthread

# Target executable name
TARGET = HW2_MCC_030402_400104801

# Source and object files
SRCS = main.c
OBJS = $(SRCS:.c=.o)

# Phony targets are not files
.PHONY: all clean clean-build run-test run-all package plots

# Default target: build the executable
all: $(TARGET)

# Rule to link the executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# Rule to compile source files into object files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# --- CLEANING TARGETS ---

# clean-build: Removes only compiled files. Used for packaging to ensure a fresh build
# without deleting the user's results.
clean-build:
	@echo "Removing old build files..."
	@rm -f $(OBJS) $(TARGET)

# clean: The main clean target. It performs a build clean AND removes the results and plots directories.
clean: clean-build
	@echo "Removing generated directories..."
	@rm -rf results plots

# --- RUNNING TARGETS ---

# run-test: Runs a single, specific test configuration.
run-test: all
	@echo "Running test configuration..."
	./$(TARGET) --data_size 150K --threads 4 --tsize 150K --flow insert insert delete insert --input 150K_set1.txt 150K_set2.txt 150K_set1.txt 150K_set2.txt

# run-all: Runs all required configurations for the project.
run-all: all
	@mkdir -p results
	@echo "Running all configurations..."
	
	@for size in 150K 300K 600K; do \
		if [ "$$size" = "150K" ]; then \
			unique_size=30; \
			set1="150K_set1.txt"; \
			set2="150K_set2.txt"; \
		elif [ "$$size" = "300K" ]; then \
			unique_size=60; \
			set1="300K_set1.txt"; \
			set2="300K_set2.txt"; \
		else \
			unique_size=120; \
			set1="600K_set1.txt"; \
			set2="600K_set2.txt"; \
		fi; \
		\
		for thread in 0 1 2 4 8 16 32 64 128 256 512 1024 2048; do \
			for factor in 3 4 5; do \
				tsize=$$(( $$unique_size * $$factor )); \
				tsize_k=$${tsize}K; \
				echo "Running: data=$$size threads=$$thread tsize=$$tsize_k"; \
				./$(TARGET) --data_size "$$size" --threads "$$thread" --tsize "$$tsize_k" \
					--flow insert insert delete insert \
					--input "$$set1" "$$set2" "$$set1" "$$set2"; \
			done; \
		done; \
	done
	
	@echo "All configurations completed. Results saved in 'results' directory."

# --- PACKAGING AND PLOTTING ---

# package: Creates the final submission .tar.gz file.
package:
	@echo "Creating submission package..."
	# 1. First, do a build-clean, then build the latest version. This does NOT delete results.
	@make clean-build
	@make all

	# 2. Create the fresh submission directory structure with a non-conflicting name.
	@rm -rf $(TARGET)-pkg $(TARGET).tar.gz
	@mkdir -p $(TARGET)-pkg/bin
	@mkdir -p $(TARGET)-pkg/src
	@mkdir -p $(TARGET)-pkg/results  # Creates an EMPTY results directory for submission.

	# 3. Copy the required files into the new directory.
	@cp $(TARGET) $(TARGET)-pkg/bin/
	@cp $(SRCS) Makefile plot_results.py $(TARGET)-pkg/src/

	# 4. Create the final archive from the temp directory, then clean it up.
	@tar -czf $(TARGET).tar.gz $(TARGET)-pkg
	@rm -rf $(TARGET)-pkg
	@echo "Package created: $(TARGET).tar.gz"

# plots: Generates plots using the Python script.
plots:
	@mkdir -p plots
	@if [ -f plot_results.py ]; then \
		python3 plot_results.py; \
		echo "Plots generated in 'plots' directory."; \
	else \
		echo "No plot_results.py found. Skipping plot generation."; \
	fi
