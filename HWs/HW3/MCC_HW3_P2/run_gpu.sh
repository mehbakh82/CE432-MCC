#!/bin/bash

# This script runs the GPU regex matcher on all three datasets.

# --- Configuration ---
# Path to your compiled executable
EXECUTABLE="./HW3_MCC_030402_400104801_GPU"

# Path to the rules file (assuming it's in the parent directory)
RULES_FILE="./rules.txt"

# Paths to the input data sets (assuming they are in the parent directory)
DATASET1="./set1.txt"
DATASET2="./set2.txt"
DATASET3="./set3.txt"

# --- Check if files exist ---
if [ ! -f "$EXECUTABLE" ]; then
    echo "Error: Executable '$EXECUTABLE' not found. Please run 'make' first."
    exit 1
fi
if [ ! -f "$RULES_FILE" ]; then
    echo "Error: Rules file '$RULES_FILE' not found."
    exit 1
fi

# --- Run Tests ---
echo "--- Running on Set 1 ---"
$EXECUTABLE $RULES_FILE $DATASET1

echo ""
echo "--- Running on Set 2 ---"
$EXECUTABLE $RULES_FILE $DATASET2

echo ""
echo "--- Running on Set 3 ---"
$EXECUTABLE $RULES_FILE $DATASET3

echo ""
echo "All GPU tests complete."

