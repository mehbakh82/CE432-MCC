#!/usr/bin/env python3
# analyze_prime.py - Performance Analysis for Prime Checker

import matplotlib.pyplot as plt
import numpy as np
import subprocess
import re
import os

def run_test(number):
    """Run the prime checker for a specific number and parse results"""
    result = subprocess.run(['./prime_checker', str(number)], 
                          capture_output=True, text=True)
    
    # Parse the output file instead
    results = {'number': number}
    with open('prime_results.txt', 'r') as f:
        content = f.read()
        
        # Extract single-threaded time
        single_match = re.search(r'Single-threaded:.*?Time: ([\d.]+) seconds', 
                                content, re.DOTALL)
        if single_match:
            results['single_time'] = float(single_match.group(1))
        
        # Extract multi-threaded times
        results['multi_times'] = {}
        thread_counts = [2, 4, 8, 16, 32, 64]
        
        # Parse the table
        lines = content.split('\n')
        for line in lines:
            if '|' in line:
                parts = line.split('|')
                if len(parts) >= 4:
                    try:
                        threads = int(parts[0].strip())
                        time = float(parts[1].strip())
                        if threads in thread_counts:
                            results['multi_times'][threads] = time
                    except:
                        pass
    
    return results

def analyze_prime_impact():
    """Analyze the impact of number being prime vs composite"""
    print("Analyzing prime vs composite performance...")
    
    test_pairs = [
        (97, 100),        # Small prime vs composite
        (1009, 1000),     # Medium prime vs composite  
        (100003, 100000), # Large prime vs composite
    ]
    
    fig, axes = plt.subplots(1, 3, figsize=(15, 5))
    
    for idx, (prime, composite) in enumerate(test_pairs):
        prime_results = run_test(prime)
        composite_results = run_test(composite)
        
        thread_counts = [1, 2, 4, 8, 16, 32, 64]
        prime_times = [prime_results.get('single_time', 0)] + \
                     [prime_results.get('multi_times', {}).get(t, 0) for t in thread_counts[1:]]
        composite_times = [composite_results.get('single_time', 0)] + \
                         [composite_results.get('multi_times', {}).get(t, 0) for t in thread_counts[1:]]
        
        axes[idx].plot(thread_counts, prime_times, 'b-o', label=f'Prime ({prime})')
        axes[idx].plot(thread_counts, composite_times, 'r-s', label=f'Composite ({composite})')
        axes[idx].set_xlabel('Number of Threads')
        axes[idx].set_ylabel('Execution Time (seconds)')
        axes[idx].set_title(f'Size: {len(str(prime))} digits')
        axes[idx].set_xscale('log', base=2)
        axes[idx].grid(True, alpha=0.3)
        axes[idx].legend()
    
    plt.suptitle('Prime vs Composite Performance Comparison')
    plt.tight_layout()
    plt.savefig('prime_vs_composite.png', dpi=150)
    plt.show()

def analyze_size_impact():
    """Analyze the impact of number size on performance"""
    print("Analyzing impact of number size...")
    
    test_numbers = [100, 10000, 1000000, 100000000]
    
    fig, axes = plt.subplots(1, 2, figsize=(12, 5))
    
    # Execution time vs size
    thread_counts = [1, 2, 4, 8, 16, 32, 64]
    
    for number in test_numbers:
        results = run_test(number)
        times = [results.get('single_time', 0)] + \
               [results.get('multi_times', {}).get(t, 0) for t in thread_counts[1:]]
        axes[0].plot(thread_counts, times, '-o', label=f'n={number}')
    
    axes[0].set_xlabel('Number of Threads')
    axes[0].set_ylabel('Execution Time (seconds)')
    axes[0].set_title('Execution Time vs Number Size')
    axes[0].set_xscale('log', base=2)
    axes[0].set_yscale('log')
    axes[0].grid(True, alpha=0.3)
    axes[0].legend()
    
    # Speedup vs size
    for number in test_numbers:
        results = run_test(number)
        single_time = results.get('single_time', 0)
        speedups = []
        for t in thread_counts:
            if t == 1:
                speedups.append(1)
            else:
                multi_time = results.get('multi_times', {}).get(t, single_time)
                speedups.append(single_time / multi_time if multi_time > 0 else 0)
        axes[1].plot(thread_counts, speedups, '-s', label=f'n={number}')
    
    # Add ideal speedup line
    axes[1].plot(thread_counts, thread_counts, 'k--', alpha=0.5, label='Ideal')
    axes[1].set_xlabel('Number of Threads')
    axes[1].set_ylabel('Speedup')
    axes[1].set_title('Speedup vs Number Size')
    axes[1].set_xscale('log', base=2)
    axes[1].grid(True, alpha=0.3)
    axes[1].legend()
    
    plt.suptitle('Impact of Number Size on Parallel Performance')
    plt.tight_layout()
    plt.savefig('size_impact.png', dpi=150)
    plt.show()

def find_crossover_point():
    """Find the number where multi-threading becomes beneficial"""
    print("Finding crossover point for multi-threading benefit...")
    
    test_numbers = [10, 100, 1000, 10000, 100000, 1000000, 10000000]
    crossover_data = []
    
    for number in test_numbers:
        results = run_test(number)
        single_time = results.get('single_time', 0)
        multi_2_time = results.get('multi_times', {}).get(2, 0)
        
        # [FIXED] Add check for single_time > 0 to prevent ZeroDivisionError
        if multi_2_time > 0 and single_time > 0:
            ratio = multi_2_time / single_time
            crossover_data.append((number, ratio))
            print(f"n={number}: ratio={ratio:.3f} {'(multi slower)' if ratio > 1 else '(multi faster)'}")
        else:
            print(f"n={number}: single-threaded time was too short to measure, skipping ratio calculation.")
    
    # Plot crossover analysis
    fig, ax = plt.subplots(figsize=(10, 6))
    
    if not crossover_data:
        print("Could not generate crossover plot: no valid data points.")
        return

    numbers = [d[0] for d in crossover_data]
    ratios = [d[1] for d in crossover_data]
    
    ax.plot(numbers, ratios, 'b-o', linewidth=2, markersize=8)
    ax.axhline(y=1, color='r', linestyle='--', label='Crossover (ratio=1)')
    ax.fill_between(numbers, 1, ratios, where=[r > 1 for r in ratios], 
                    color='red', alpha=0.3, label='Multi-threading slower')
    ax.fill_between(numbers, ratios, 1, where=[r <= 1 for r in ratios], 
                    color='green', alpha=0.3, label='Multi-threading faster')
    
    ax.set_xlabel('Number Size', fontsize=12)
    ax.set_ylabel('Multi-thread Time / Single-thread Time', fontsize=12)
    ax.set_title('Multi-threading Efficiency Crossover Analysis', fontsize=14)
    ax.set_xscale('log')
    ax.grid(True, alpha=0.3)
    ax.legend()
    
    # Find approximate crossover point
    for i in range(len(ratios) - 1):
        if ratios[i] > 1 and ratios[i+1] <= 1:
            crossover = numbers[i] + (numbers[i+1] - numbers[i]) * (1 - ratios[i]) / (ratios[i+1] - ratios[i])
            ax.axvline(x=crossover, color='orange', linestyle=':', linewidth=2)
            ax.text(crossover, 1.5, f'Crossover ≈ {int(crossover)}', 
                   rotation=90, verticalalignment='bottom')
    
    plt.tight_layout()
    plt.savefig('crossover_analysis.png', dpi=150)
    plt.show()

def analyze_thread_scaling():
    """Analyze how thread count affects performance"""
    print("Analyzing thread scaling efficiency...")
    
    test_numbers = [1000, 100000, 10000000]
    
    fig, axes = plt.subplots(2, 2, figsize=(12, 10))
    
    thread_counts = [1, 2, 4, 8, 16, 32, 64]
    
    for number in test_numbers:
        results = run_test(number)
        single_time = results.get('single_time', 0)
        
        times = [single_time] + [results.get('multi_times', {}).get(t, 0) for t in thread_counts[1:]]
        speedups = [1] + [single_time / results.get('multi_times', {}).get(t, single_time) if results.get('multi_times', {}).get(t, 0) > 0 else 0
                         for t in thread_counts[1:]]
        efficiencies = [s / t * 100 if t > 0 else 0 for s, t in zip(speedups, thread_counts)]
        
        # Execution time
        axes[0, 0].plot(thread_counts, times, '-o', label=f'n={number}')
        
        # Speedup
        axes[0, 1].plot(thread_counts, speedups, '-s', label=f'n={number}')
        
        # Efficiency
        axes[1, 0].plot(thread_counts, efficiencies, '-^', label=f'n={number}')
        
        # Speedup/thread ratio
        ratios = [s / t if t > 0 else 0 for s, t in zip(speedups, thread_counts)]
        axes[1, 1].plot(thread_counts, ratios, '-d', label=f'n={number}')
    
    # Configure subplots
    axes[0, 0].set_xlabel('Threads')
    axes[0, 0].set_ylabel('Time (s)')
    axes[0, 0].set_title('Execution Time')
    axes[0, 0].set_xscale('log', base=2)
    axes[0, 0].set_yscale('log')
    axes[0, 0].grid(True, alpha=0.3)
    axes[0, 0].legend()
    
    axes[0, 1].plot(thread_counts, thread_counts, 'k--', alpha=0.5, label='Ideal')
    axes[0, 1].set_xlabel('Threads')
    axes[0, 1].set_ylabel('Speedup')
    axes[0, 1].set_title('Speedup')
    axes[0, 1].set_xscale('log', base=2)
    axes[0, 1].grid(True, alpha=0.3)
    axes[0, 1].legend()
    
    axes[1, 0].axhline(y=100, color='g', linestyle='--', alpha=0.5, label='100% efficiency')
    axes[1, 0].set_xlabel('Threads')
    axes[1, 0].set_ylabel('Efficiency (%)')
    axes[1, 0].set_title('Parallel Efficiency')
    axes[1, 0].set_xscale('log', base=2)
    axes[1, 0].grid(True, alpha=0.3)
    axes[1, 0].legend()
    
    axes[1, 1].axhline(y=1, color='g', linestyle='--', alpha=0.5, label='Perfect scaling')
    axes[1, 1].set_xlabel('Threads')
    axes[1, 1].set_ylabel('Speedup/Thread')
    axes[1, 1].set_title('Scaling Factor')
    axes[1, 1].set_xscale('log', base=2)
    axes[1, 1].grid(True, alpha=0.3)
    axes[1, 1].legend()
    
    plt.suptitle('Thread Scaling Analysis', fontsize=14)
    plt.tight_layout()
    plt.savefig('thread_scaling.png', dpi=150)
    plt.show()

def main():
    # Check if prime_checker exists
    if not os.path.exists('./prime_checker'):
        print("Error: prime_checker executable not found!")
        print("Please run 'make' first to build the program.")
        return
    
    print("="*50)
    print("Prime Number Checker - Performance Analysis")
    print("="*50)
    
    # Run all analyses
    analyze_prime_impact()
    analyze_size_impact()
    find_crossover_point()
    analyze_thread_scaling()
    
    print("\n" + "="*50)
    print("Analysis complete! Generated graphs:")
    print("  - prime_vs_composite.png")
    print("  - size_impact.png")
    print("  - crossover_analysis.png")
    print("  - thread_scaling.png")
    print("="*50)

if __name__ == "__main__":
    main()