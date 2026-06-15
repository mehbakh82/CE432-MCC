#!/bin/bash

# This script runs the Regex matcher on all provided datasets.

# --- Configuration ---
# The name of your compiled program (should match TARGET in Makefile)
EXECUTABLE="./HW3_MCC_030402_400104801"

# The file containing the regex rules
RULES_FILE="rules.txt"

# An array of the dataset files to test against
DATA_FILES=("set1.txt" "set2.txt" "set3.txt")


# --- Script Logic ---
# 1. Check if the executable exists. If not, try to build it.
if [ ! -f "$EXECUTABLE" ]; then
    echo "Executable '$EXECUTABLE' not found. Trying to build it with 'make'..."
    make
    if [ ! -f "$EXECUTABLE" ]; then
        echo "Build failed. Please check your environment and Makefile."
        exit 1
    fi
fi

# 2. Check if the rules file exists.
if [ ! -f "$RULES_FILE" ]; then
    echo "Error: Rules file '$RULES_FILE' not found."
    exit 1
fi

# 3. Loop through the data files and run the program
for dataset in "${DATA_FILES[@]}"; do
    if [ ! -f "$dataset" ]; then
        echo "Warning: Data file '$dataset' not found. Skipping."
        continue
    fi
    
    echo "--------------------------------------------------------"
    echo "Running tests on dataset: $dataset"
    echo "--------------------------------------------------------"
    
    # Run the executable with the rules and the current dataset
    "$EXECUTABLE" "$RULES_FILE" "$dataset"
    
    echo "" # Add a newline for better readability
done

echo "--------------------------------------------------------"
echo "All tests complete."
echo "Check the 'matches_*.txt' and 'Results_*.csv' files for output."
echo "--------------------------------------------------------"
