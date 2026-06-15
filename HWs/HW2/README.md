
# Multithreaded Hash Table with Dynamic Operations

This project implements a high-performance, concurrent hash table in C that supports dynamic `insert` and `delete` operations. The system is designed to process sequences of operations on large datasets, using fine-grained locking with POSIX Threads (pthreads) to manage concurrency and ensure thread safety.

## System Requirements

-   A C99-compliant C compiler (e.g., GCC, Clang)
-   POSIX Threads (pthreads) library
-   A Unix-like environment (e.g., Linux, macOS)
-   Python 3.x with `matplotlib` and `pandas` for generating performance plots

## Building the Project

To build the executable, simply run the `make` command in the project's root directory:

```bash
make
```

This will compile the source code and create the executable file `HW2_MCC_030402_400104801` in the current directory.

## Running the Project

The program is configured via command-line arguments, including a new `--flow` parameter that defines a sequence of actions.

#### Command Format:

```bash
./HW2_MCC_030402_400104801 --data_size <size> --threads <count> --tsize <size> \
    --flow <action1> <action2> ... \
    --input <file1> <file2> ...
```

#### Parameters:

  - `--data_size`: The total size of the dataset (e.g., `150K`, `300K`, `600K`).
  - `--threads`: The number of worker threads to use. `0` defaults to single-threaded execution.
  - `--tsize`: The total size of the hash table (e.g., `90K`, `120K`).
  - `--flow`: A space-separated list of actions to perform (`insert` or `delete`).
  - `--input`: A space-separated list of input files. The number of files must match the number of actions.

#### Example (`make run-test`):

This command runs a pre-defined test case with a four-step flow.

```bash
./HW2_MCC_030402_400104801 --data_size 150K --threads 4 --tsize 150K \
    --flow insert insert delete insert \
    --input 150K_set1.txt 150K_set2.txt 150K_set1.txt 150K_set2.txt
```

## Makefile Targets

The `Makefile` provides several targets to automate common tasks:

  - `make` or `make all`: Compiles the source code and creates the executable.
  - `make clean`: Removes all build artifacts (`.o` files, the executable) and deletes the `results` and `plots` directories.
  - `make run-test`: Runs a single, pre-configured test case for quick validation.
  - `make run-all`: Executes all 117 required test configurations. This will take a significant amount of time.
  - `make plots`: Runs the `plot_results.py` script to generate performance graphs from the data in the `results` directory.
  - `make package`: Creates a `HW2_MCC_030402_400104801.tar.gz` archive ready for submission. This command ensures a clean build and includes all necessary source files while creating an empty `results` directory to keep the file size small.

## Project Structure (Submission Package)

The `make package` command will generate an archive with the following structure:

```
HW2_MCC_030402_400104801/
  ├── bin/
  │   └── HW2_MCC_030402_400104801    # Binary executable
  ├── src/
  │   ├── main.c                      # Main C source code
  │   ├── Makefile                    # The project's Makefile
  │   └── plot_results.py             # Python script for analysis
  └── results/                        # An empty directory for results
```

## Understanding the Results

After running tests, the `results/` directory will be populated with output files. Each file corresponds to a single test configuration and contains a breakdown of each action in the flow.

#### Example Result File:

`results/Results_HW2_MCC_030402_400104801_150K_4_150K_insert_insert_delete_insert.txt`

```
Actions: insert
ExecutionTime: 98.54 ms
NumberOfHandledCollision: 2770
data1:index:T/F,data2:index:T/F,...

Actions: insert
ExecutionTime: 54.45 ms
NumberOfHandledCollision: 8479
data1:index:T/F,data2:index:T/F,...

...
```

## Comprehensive Testing and Analysis

To perform a full evaluation of the project:

1.  **Run all test configurations:**

    ```bash
    make run-all
    ```

2.  **Generate performance plots from the results:**

    ```bash
    make plots
    ```
    or
    
    ```bash
    pyhton3 plot_results.py
    ```

This will create PNG graphs in the `plots/` directory, visualizing execution time and collision counts versus thread count, as well as a breakdown of time spent per action.

For a detailed analysis of these results, please refer to the project report.
