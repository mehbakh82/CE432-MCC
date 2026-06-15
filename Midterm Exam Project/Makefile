CC = gcc
CFLAGS = -Wall -Wextra -O2 -pthread
TARGET = MCC_030402_400104801_exe  # Changed executable name
SRCS = main.c
OBJS = $(SRCS:.c=.o)

.PHONY: all clean run

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

run:
	@echo "Running with sample parameters:"
	./$(TARGET) --data_size 150K --threads 4 --tsize 300K --input data_150K.txt

# Target for running all configurations
run-all:
	@mkdir -p results
	@echo "Running all configurations..."
	
	@for size in 150K 300K 600K; do \
		if [ "$$size" = "150K" ]; then \
			input_file="data_150K.txt"; \
			for thread in 0 1 2 4 8 16 32 64 128 256 512 1024 2048; do \
				for tsize in 60K 90K 120K; do \
					echo "Running with data_size=$$size threads=$$thread tsize=$$tsize input=$$input_file"; \
					./$(TARGET) --data_size "$$size" --threads "$$thread" --tsize "$$tsize" --input "$$input_file"; \
				done; \
			done; \
		elif [ "$$size" = "300K" ]; then \
			input_file="data_300K.txt"; \
			for thread in 0 1 2 4 8 16 32 64 128 256 512 1024 2048; do \
				for tsize in 120K 180K 240K; do \
					echo "Running with data_size=$$size threads=$$thread tsize=$$tsize input=$$input_file"; \
					./$(TARGET) --data_size "$$size" --threads "$$thread" --tsize "$$tsize" --input "$$input_file"; \
				done; \
			done; \
		else \
			input_file="data_600K.txt"; \
			for thread in 0 1 2 4 8 16 32 64 128 256 512 1024 2048; do \
				for tsize in 240K 360K 480K; do \
					echo "Running with data_size=$$size threads=$$thread tsize=$$tsize input=$$input_file"; \
					./$(TARGET) --data_size "$$size" --threads "$$thread" --tsize "$$tsize" --input "$$input_file"; \
				done; \
			done; \
		fi; \
	done
	
	@echo "All configurations completed. Results saved in 'results' directory."

# Target for generating plots
plots: 
	@mkdir -p plots
	python3 plot_results.py
	@echo "Plots generated in 'plots' directory."

# Target for creating the submission structure
package:
	@echo "Creating submission package..."
	@rm -rf MCC_030402_400104801 MCC_030402_400104801.tar.gz
	@mkdir -p MCC_030402_400104801/bin
	@mkdir -p MCC_030402_400104801/src
	@mkdir -p MCC_030402_400104801/results
	@cp $(TARGET) MCC_030402_400104801/bin/MCC_030402_400104801
	@cp $(SRCS) Makefile plot_results.py MCC_030402_400104801/src/
	@cp -r results/* MCC_030402_400104801/results/ 2>/dev/null || true
	@tar -czf MCC_030402_400104801.tar.gz MCC_030402_400104801
	@rm -rf MCC_030402_400104801
	@echo "Package created: MCC_030402_400104801.tar.gz"