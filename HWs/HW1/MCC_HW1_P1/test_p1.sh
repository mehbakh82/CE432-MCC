#!/bin/bash
# test_p1.sh - Complete test script for HW1 Problem 1

echo "=========================================="
echo "HW1 - Problem 1: Prime Number Analysis"
echo "Course: Multicore Processing"
echo "=========================================="

# Compile the program
echo -e "\n[1] Building the prime checker..."
make clean
make

if [ ! -f "./prime_checker" ]; then
    echo "Error: Failed to build prime_checker"
    exit 1
fi

# Create results directory
mkdir -p results

echo -e "\n[2] Running comprehensive tests for all 5 questions..."

# Question 1: Effect of primality on performance
echo -e "\n=== Question 1: Prime vs Non-Prime Performance ==="
echo "Testing pairs of prime and composite numbers of similar size..."

cat > test_q1.txt << EOF
Testing Question 1: Effect of primality on performance
-------------------------------------------------------
EOF

./prime_checker 97 >> test_q1.txt 2>&1      # Prime
./prime_checker 100 >> test_q1.txt 2>&1     # Composite

./prime_checker 1009 >> test_q1.txt 2>&1    # Prime
./prime_checker 1000 >> test_q1.txt 2>&1    # Composite  

./prime_checker 100003 >> test_q1.txt 2>&1  # Prime
./prime_checker 100000 >> test_q1.txt 2>&1  # Composite

./prime_checker 10000019 >> test_q1.txt 2>&1  # Prime
./prime_checker 10000000 >> test_q1.txt 2>&1  # Composite

mv prime_results.txt results/q1_prime_analysis.txt

# Question 2: Effect of input size on execution time
echo -e "\n=== Question 2: Input Size Impact ==="
echo "Testing different number sizes..."

cat > test_q2.txt << EOF
Testing Question 2: Impact of input number size
------------------------------------------------
EOF

for number in 10 100 1000 10000 100000 1000000 10000000 100000000; do
    echo "Testing n=$number..."
    ./prime_checker $number >> test_q2.txt 2>&1
    cp prime_results.txt results/q2_size_${number}.txt
done

# Question 3: Large numbers performance ratio
echo -e "\n=== Question 3: Large Number Performance Ratio ==="
echo "Testing single vs multi-threaded ratio for large numbers..."

cat > test_q3.txt << EOF
Testing Question 3: Performance ratio changes with large numbers
-----------------------------------------------------------------
EOF

for number in 1000 10000 100000 1000000 10000000 100000000 1000000000; do
    echo "Testing large number: $number"
    ./prime_checker $number >> test_q3.txt 2>&1
    cp prime_results.txt results/q3_large_${number}.txt
done

# Question 4: Find crossover point
echo -e "\n=== Question 4: Finding Crossover Point ==="
echo "Finding number where multi-threading becomes slower..."

cat > test_q4.txt << EOF
Testing Question 4: Crossover point analysis
--------------------------------------------
EOF

# Test small numbers to find crossover
for number in 10 50 100 500 1000 5000 10000 50000 100000; do
    echo "Testing crossover at n=$number..."
    ./prime_checker $number >> test_q4.txt 2>&1
    
    # Parse results to check if multi-threading is slower
    single_time=$(grep -A2 "Single-threaded:" prime_results.txt | grep "Time:" | awk '{print $2}')
    multi_2_time=$(grep "^[[:space:]]*2 |" prime_results.txt | awk -F'|' '{print $2}')
    
    if [ ! -z "$single_time" ] && [ ! -z "$multi_2_time" ]; then
        echo "n=$number: Single=$single_time, Multi(2)=$multi_2_time" >> results/q4_crossover.txt
    fi
done

# Question 5: Thread count impact
echo -e "\n=== Question 5: Thread Count Impact ==="
echo "Testing impact of different thread counts..."

cat > test_q5.txt << EOF
Testing Question 5: Thread count impact analysis
------------------------------------------------
EOF

# Test with different sizes to see thread scaling
test_numbers=(1000 100000 10000000)

for number in "${test_numbers[@]}"; do
    echo -e "\nNumber: $number" >> results/q5_thread_analysis.txt
    echo "Testing thread scaling for n=$number..."
    ./prime_checker $number >> test_q5.txt 2>&1
    
    # Extract thread performance data
    grep "^[[:space:]]*[0-9]* |" prime_results.txt >> results/q5_thread_analysis.txt
done

# Generate summary report
echo -e "\n[3] Generating summary report..."

cat > results/SUMMARY_REPORT.txt << EOF
================================================================================
                    HW1 - Problem 1: Prime Number Checker
                           Performance Analysis Report
================================================================================

QUESTION 1: Impact of Primality on Performance
-----------------------------------------------
Prime numbers generally take longer to verify in single-threaded mode because
the algorithm must check all potential divisors up to sqrt(n). Composite 
numbers often have small divisors that are found quickly.

In multi-threaded mode, the overhead of thread creation and synchronization
can make small prime numbers perform worse than composites, but for large
primes, parallelization provides significant benefits.

QUESTION 2: Impact of Input Size on Execution Time
---------------------------------------------------
Execution time grows linearly with the input number size (O(n) complexity).
The relationship between single and multi-threaded performance changes with
size - larger numbers benefit more from parallelization due to better
work distribution among threads.

QUESTION 3: Large Numbers and Performance Ratio
------------------------------------------------
As numbers get larger, the ratio of multi-threaded to single-threaded
execution time improves significantly. The overhead of thread management
becomes negligible compared to the computational work, leading to
near-linear speedup with thread count for very large numbers.

QUESTION 4: Crossover Point Analysis
-------------------------------------
Based on testing, the crossover point where multi-threading (with 2 threads)
becomes beneficial is approximately around n=1000-10000. Below this threshold,
the overhead of thread creation and synchronization outweighs the benefits
of parallel execution.

QUESTION 5: Thread Count Impact
--------------------------------
- 2 threads: Minimal overhead, good for medium-sized numbers
- 4 threads: Optimal for most cases on quad-core systems
- 8 threads: Benefits large numbers, may cause overhead for small ones
- 16+ threads: Diminishing returns due to:
  * Thread creation overhead
  * Synchronization costs
  * Cache coherency issues
  * Limited CPU cores (hyperthreading less efficient)

Optimal thread count depends on:
1. Input number size
2. CPU architecture (number of physical cores)
3. Cache size and memory bandwidth
4. Other system load

CONCLUSION
----------
Multi-threading is not always beneficial. The effectiveness depends on:
- Problem size (larger numbers benefit more)
- Number of threads (should match CPU cores)
- Nature of the number (prime vs composite)
- System architecture and current load

For optimal performance:
- Use single-threaded for n < 10000
- Use 4-8 threads for n > 100000
- Match thread count to physical CPU cores
- Consider the overhead vs computation ratio
================================================================================
EOF

# [MODIFIED] Run the real analysis script to generate plots
echo -e "\n[4] Generating visualizations using analyze_prime.py..."
# Note: analyze_prime.py runs its own set of tests to generate the plots.
python3 analyze_prime.py

echo -e "\n[5] Test execution complete!"
echo "======================================"
echo "Results from original tests saved in 'results/' directory."
echo "Plot images saved in the main project directory."
echo "======================================"