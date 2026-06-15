#!/bin/bash

echo "==================================="
echo "Setting up Hash Pipeline Problem 2"
echo "==================================="

# Make all scripts executable
chmod +x test_p2.sh
chmod +x generate_inputs.py
chmod +x analyze_hash.py

# Clean any previous builds
make clean

# Build the hash pipeline program
echo ""
echo "Building hash_pipeline..."
make

if [ $? -ne 0 ]; then
    echo "Error: Failed to build hash_pipeline"
    echo "Make sure you have OpenSSL development libraries installed:"
    echo "  sudo apt-get install libssl-dev"
    exit 1
fi

# Generate input files
echo ""
echo "Generating test input files..."
python3 generate_inputs.py

if [ $? -ne 0 ]; then
    echo "Error: Failed to generate input files"
    echo "Make sure Python 3 is installed"
    exit 1
fi

echo ""
echo "==================================="
echo "Setup Complete!"
echo "==================================="
echo ""
echo "To run the complete test suite:"
echo "  ./test_p2.sh"
echo ""
echo "To analyze results after testing:"
echo "  python3 analyze_hash.py"
echo ""
echo "Or run everything at once:"
echo "  make full_test"
echo ""