#!/bin/bash

# Complete test script for Hash Pipeline (Problem 2)
# Tests with all required thread counts and iteration numbers

echo "=================================="
echo "Hash Pipeline Complete Test Suite"
echo "=================================="

# Clear previous results
rm -f hash_timing.txt
echo "mode,threads,iterations,file_size,time" > hash_timing.txt

# Thread counts to test
THREADS=(2 4 8 16 32)

# Iteration counts to test
ITERATIONS=(10 100 1000 10000 100000)

# Input files to test
INPUT_FILES=("input_small.txt" "input_medium.txt" "input_large.txt" "input_xlarge.txt")

# Function to run a single test
run_test() {
    local input_file=$1
    local num_threads=$2
    local num_iterations=$3
    local mode=$4
    local mode_name=$5
    
    echo -n "Testing $mode_name with T=$num_threads, N=$num_iterations, File=$input_file... "
    
    output_file="output_${mode_name}_t${num_threads}_n${num_iterations}_$(basename $input_file .txt).txt"
    
    # Run the test
    ./hash_pipeline "$input_file" "$output_file" "$num_threads" "$num_iterations" "$mode" > /dev/null 2>&1
    
    if [ $? -eq 0 ]; then
        echo "Done"
    else
        echo "Failed"
    fi
}

# Test 1: Test with different thread counts (T values)
echo ""
echo "=== Test 1: Different Thread Counts (T) ==="
echo "Testing with N=1000 iterations, medium input file"
echo ""

for t in "${THREADS[@]}"; do
    echo "--- Testing with T=$t threads ---"
    run_test "input_medium.txt" "$t" 1000 0 "single"
    run_test "input_medium.txt" "$t" 1000 1 "multi"
done

# Test 2: Test with different iteration counts (N values)
echo ""
echo "=== Test 2: Different Iteration Counts (N) ==="
echo "Testing with T=8 threads, medium input file"
echo ""

for n in "${ITERATIONS[@]}"; do
    echo "--- Testing with N=$n iterations ---"
    run_test "input_medium.txt" 8 "$n" 0 "single"
    run_test "input_medium.txt" 8 "$n" 1 "multi"
done

# Test 3: Test with different input file sizes
echo ""
echo "=== Test 3: Different Input File Sizes ==="
echo "Testing with T=8 threads, N=1000 iterations"
echo ""

for input_file in "${INPUT_FILES[@]}"; do
    if [ -f "$input_file" ]; then
        echo "--- Testing with $input_file ---"
        run_test "$input_file" 8 1000 0 "single"
        run_test "$input_file" 8 1000 1 "multi"
    fi
done

# Test 4: Complete matrix test for analysis
echo ""
echo "=== Test 4: Complete Matrix Test ==="
echo "Running comprehensive tests for all combinations"
echo ""

total_tests=$((${#THREADS[@]} * ${#ITERATIONS[@]} * ${#INPUT_FILES[@]} * 2))
current_test=0

for input_file in "${INPUT_FILES[@]}"; do
    if [ -f "$input_file" ]; then
        for t in "${THREADS[@]}"; do
            for n in "${ITERATIONS[@]}"; do
                current_test=$((current_test + 2))
                progress=$((current_test * 100 / total_tests))
                echo -ne "\rProgress: $progress% ($current_test/$total_tests tests)"
                
                # Run both single and multi-threaded versions
                ./hash_pipeline "$input_file" "out_s.txt" "$t" "$n" 0 > /dev/null 2>&1
                ./hash_pipeline "$input_file" "out_m.txt" "$t" "$n" 1 > /dev/null 2>&1
            done
        done
    fi
done

echo -e "\n"

# Test 5: Performance comparison for finding optimal thread count
echo ""
echo "=== Test 5: Finding Optimal Thread Count ==="
echo "Testing to find the best thread count for different scenarios"
echo ""

# Test with small iterations (N=10)
echo "Small iterations (N=10):"
for t in "${THREADS[@]}"; do
    run_test "input_large.txt" "$t" 10 1 "multi"
done

# Test with large iterations (N=10000)
echo ""
echo "Large iterations (N=10000):"
for t in "${THREADS[@]}"; do
    run_test "input_large.txt" "$t" 10000 1 "multi"
done

# Display summary
echo ""
echo "=================================="
echo "Test Suite Completed!"
echo "=================================="
echo ""
echo "Results saved to:"
echo "  - hash_timing.txt (timing data)"
echo "  - output_*.txt (hash outputs)"
echo ""
echo "To analyze results, run: python3 analyze_hash.py"
echo ""

# Check if timing file has data
if [ -f hash_timing.txt ]; then
    num_lines=$(wc -l < hash_timing.txt)
    echo "Total timing records: $((num_lines - 1))"
fi