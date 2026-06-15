#!/usr/bin/env python3
"""
Generate test input files for hash pipeline testing
"""

import random
import string

def generate_random_string(length):
    """Generate a random string of specified length"""
    return ''.join(random.choices(string.ascii_letters + string.digits, k=length))

def create_input_file(filename, num_lines, line_length):
    """Create an input file with specified number of lines"""
    with open(filename, 'w') as f:
        for i in range(num_lines):
            f.write(f"Line_{i:04d}_{generate_random_string(line_length)}\n")
    print(f"Created {filename} with {num_lines} lines")

# Create input files with different sizes
input_configs = [
    ("input_small.txt", 10, 50),      # 10 lines, small file
    ("input_medium.txt", 100, 100),   # 100 lines, medium file
    ("input_large.txt", 1000, 200),   # 1000 lines, large file
    ("input_xlarge.txt", 5000, 300),  # 5000 lines, extra large file
]

for filename, num_lines, line_length in input_configs:
    create_input_file(filename, num_lines, line_length)

print("\nAll input files generated successfully!")