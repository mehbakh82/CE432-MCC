# Multithreaded Cryptographic Hash Pipeline

**Author:** Mehran Bakhtiari (400104801)
**Course:** Multicore Processing - Assignment 1, Problem 2
**Institution:** Sharif University of Technology

---

## 1. Project Overview

This project is a C implementation of a multi-stage, task-parallel pipeline that performs sequential cryptographic hashing. It reads data from an input file and passes it through a chain of threads. Odd-numbered threads apply the SHA1 algorithm, and even-numbered threads apply the MD5 algorithm, each for a specified number of iterations.

The implementation uses the POSIX Threads (pthread) library, with mutexes and condition variables to manage the producer-consumer relationship between pipeline stages. The project includes a comprehensive test suite and a Python analysis script to evaluate performance based on pipeline depth (thread count), workload per stage (iteration count), and input data size.

## 2. Features

-   **Multi-threaded Pipeline:** A task-parallel implementation using a chain of threads connected by synchronized buffers.
-   **Single-Threaded Simulation:** A sequential simulation of the pipeline logic for accurate performance comparison.
-   **Producer-Consumer Pattern:** Uses `pthread_mutex_t` and `pthread_cond_t` for robust synchronization between pipeline stages.
-   **Automated Setup:** A `setup.sh` script prepares the environment, builds the code, and generates test files.
-   **Comprehensive Testing:** The `test_p2.sh` script runs hundreds of tests to collect detailed performance data across all specified parameters.
-   **Advanced Analysis:** An `analyze_hash.py` script uses `pandas` and `matplotlib` to parse the test data and generate in-depth visualizations of the pipeline's performance.

## 3. Requirements

-   `gcc` (or a compatible C compiler) and `make`
-   POSIX Threads (`pthread`) library
-   **OpenSSL Development Library** (e.g., `libssl-dev` on Ubuntu)
-   Python 3
-   Python libraries: `pandas`, `matplotlib`, `numpy`

## 4. Usage

The project includes scripts to automate the entire setup, testing, and analysis workflow. The recommended method is to use the `Makefile` targets.

### Recommended Workflow

**Step 1: Run the Setup Script (Once)**

Before the first run, execute the `setup.sh` script. This will set the correct permissions for all scripts, build the C program, and generate the necessary test input files.

```bash
sh setup.sh
```

or on on Ubuntu (and other Linux systems):

```bash
./setup.sh
```

Note that before the first run, you need to give the test script execute permissions.

```bash
chmod +x setup.sh
```

**Step 2: Run the Complete Test and Analysis**

Use the `full_test` target in the `Makefile`. This single command will clean previous results, build the code, generate inputs, run all tests, and perform the final analysis.

**Note:** This is a comprehensive test and may take a significant amount of time to complete.

```bash
make full_test
```

### Step 3: View the Results

After the command finishes, the results will be available as:
-   `hash_timing.txt`: A CSV file with all raw performance data.
-   `hash_thread_scaling.jpg`: A plot analyzing performance vs. thread count.
-   `hash_iteration_impact.jpg`: A plot analyzing performance vs. iteration count.
-   `hash_input_size_impact.jpg`: A plot analyzing performance vs. input file size.

### Cleaning Up

To remove all generated executables, logs, plots, and input/output files, use the `make clean` command.

```bash
make clean
```

## 5. Project Structure

```
.
├── Makefile                # Build script, compatible with Linux and macOS.
├── setup.sh                # One-time setup script.
├── generate_inputs.py      # Script to create test data.
├── hash_pipeline.c         # The C source code for the pipeline.
├── hash_pipeline           # The compiled C executable.
├── test_p2.sh              # The comprehensive test runner script.
├── analyze_hash.py         # Python script for result analysis and plotting.
├── hash_timing.txt         # The primary CSV output with performance data.
├── *.png / *.jpg           # Generated analysis plots.
├── input_*.txt             # Generated test input files.
└── output_*.txt            # The final hash outputs for each test case.
```