# Multithreaded Prime Number Checker

**Author:** Mehran Bakhtiari (400104801)
**Course:** Multicore Processing - Assignment 1, Problem 1
**Institution:** Sharif University of Technology

---

## 1. Project Overview

This project provides a C implementation for checking if a number is prime and counting its divisors using both a single-threaded and a multi-threaded approach. The multi-threaded version utilizes the POSIX Threads (pthread) library to parallelize the computation.

The primary goal is to analyze and compare the performance of these two methods, focusing on how execution time is affected by the input number's size, its primality, and the number of threads used.

## 2. Features

-   **Single-Threaded Mode:** A baseline implementation for performance comparison.
-   **Multi-Threaded Mode:** A data-parallel implementation using pthreads to divide the workload.
-   **Performance Analysis:** The program measures execution time, speedup, and parallel efficiency.
-   **Automated Testing:** A comprehensive shell script (`test_p1.sh`) runs a full suite of tests to gather data for analysis.
-   **Automated Visualization:** A Python script (`analyze_prime.py`) processes the test results and generates detailed plots for the required analysis points.

## 3. Requirements

-   `gcc` (or a compatible C compiler) and `make`
-   POSIX Threads (`pthread`) library
-   Python 3
-   Python libraries: `matplotlib`, `numpy`

## 4. Usage

The project is designed to be run easily from the command line.

### Step 1: Build the Program

Compile the C code using the provided `Makefile`.

```bash
make
```

### Step 2: Run the Full Test and Analysis

Execute the main test script. This script will automatically run a series of tests on different numbers and thread counts, and then it will call the Python script to generate the final analysis plots.

```bash
sh test_p1.sh
```

or on on Ubuntu (and other Linux systems):

```bash
./test_p1.sh
```

Note that before the first run, you need to give the test script execute permissions.

```bash
chmod +x test_p1.sh
```

### Step 3: View the Results

After the script finishes, you will find four new `.png` image files in the project directory, which contain the complete performance analysis:
-   `prime_vs_composite.png`
-   `size_impact.png`
-   `crossover_analysis.png`
-   `thread_scaling.png`

### Cleaning Up

To remove all generated executables, logs, and plots, use the `make clean` command.

```bash
make clean
```

## 5. Project Structure

```
.
├── Makefile                # Build script for the project.
├── analyze_prime.py        # Python script for result analysis and visualization.
├── prime_checker           # The compiled C executable.
├── prime_checker.c         # The C source code.
├── prime_results.txt       # Temporary output file used by the scripts.
├── test_p1.sh              # The main test runner script.
├── *.png                   # Generated analysis plots.
└── results/                # Directory containing detailed text logs from tests.
```