# Multithreaded Index Mapping with Collision Handling

This project implements a high-performance index mapping system that efficiently maps data items to unique indices while properly handling collisions in a multithreaded environment.

## System Requirements

- GCC compiler with C99 support
- POSIX Threads (pthread) library
- Linux/Unix environment (Ubuntu 22.04 recommended)
- Python 3.x with matplotlib, pandas, and numpy (for plotting)

## Building the Project

Clone the repository and build the project using the provided Makefile:

```bash
# Build the executable
make
```

## Running the Project

The program can be run with different configurations:

```bash
# Basic command format
./MCC_030402_400104801_exe --data_size <size> --threads <count> --tsize <size> --input <file>

# Example: Run with 150K data, 4 threads, and 300K table size
./MCC_030402_400104801_exe --data_size 150K --threads 4 --tsize 300K --input data_150K.txt
```

### Parameters:

- `--data_size`: Size of data to process (150K, 300K, or 600K)
- `--threads`: Number of threads to use (0 for single-threaded, 1-2048 for multi-threaded)
- `--tsize`: Size of the hash table (2x, 3x, or 4x the unique data count)
- `--input`: Input data file

## Makefile Targets

The project includes several Makefile targets to simplify building and testing:

- `make` or `make all`: Build the executable
- `make clean`: Remove build artifacts
- `make run`: Run a sample test with predefined parameters
- `make run-all`: Run all 99 test configurations and save results
- `make plots`: Generate performance analysis charts from the results
- `make package`: Create a submission package (.tar.gz) with the proper directory structure

## Project Structure

```
MCC_030402_400104801/
  ├── bin/                # Binary executable
  │   └── MCC_030402_400104801
  ├── src/                # Source code
  │   ├── main.c
  │   ├── Makefile
  │   └── plot_results.py
  └── results/            # Test results
      └── Results_MCC_030402_400104801_*.txt
```

## Understanding the Results

After running tests, two types of result files are generated:

1. **Performance results**: Files named `Results_MCC_030402_400104801_<data_size>_<threads>_<tsize>.txt` contain execution time and collision counts:
   ```
   ExecutionTime: 42.70 ms
   NumberOfHandledCollision: 15138
   ```

2. **Index mapping results**: Files named `indices_<data_size>_<threads>_<tsize>.txt` contain the generated indices for each data item.

## Generating Performance Charts

After running all tests, you can generate analysis charts:

```bash
make plots
```

This will create visualizations in the `plots/` directory showing:
- Execution time vs. thread count for different configurations
- Collision counts vs. thread count for different configurations

## Comprehensive Testing

To run all test configurations (99 total) and generate all charts:

```bash
# Run all tests (this will take some time)
make run-all

# Generate plots from the results
make plots
```

## Creating Submission Package

```bash
make package
```

This will create `MCC_030402_400104801.tar.gz` with the proper directory structure for submission.


For detailed analysis and performance charts, refer to the project report.