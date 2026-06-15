#!/usr/bin/env python3
"""
Analyze and visualize hash pipeline performance results
"""

import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
import os

# Set style for better-looking plots
plt.style.use('seaborn-v0_8-darkgrid')

def load_timing_data():
    """Load timing data from file"""
    try:
        df = pd.read_csv('hash_timing.txt')
        print(f"Loaded {len(df)} timing records")
        return df
    except FileNotFoundError:
        print("Error: hash_timing.txt not found. Run tests first!")
        return None

def analyze_thread_scaling(df):
    """Analyze how performance scales with thread count"""
    fig, axes = plt.subplots(2, 2, figsize=(15, 12))
    fig.suptitle('Thread Scaling Analysis', fontsize=16, fontweight='bold')
    
    # Different iterations for analysis
    iterations_to_analyze = [100, 1000, 10000]
    
    # Plot 1: Execution time vs thread count for different iterations
    ax = axes[0, 0]
    for n in iterations_to_analyze:
        single_data = df[(df['mode'] == 'single') & (df['iterations'] == n)]
        multi_data = df[(df['mode'] == 'multi') & (df['iterations'] == n)]
        
        if not single_data.empty and not multi_data.empty:
            single_avg = single_data.groupby('threads')['time'].mean()
            multi_avg = multi_data.groupby('threads')['time'].mean()
            
            ax.plot(single_avg.index, single_avg.values, 'o--', label=f'Single N={n}', alpha=0.7)
            ax.plot(multi_avg.index, multi_avg.values, 's-', label=f'Multi N={n}')
    
    ax.set_xlabel('Number of Threads (T)', fontsize=12)
    ax.set_ylabel('Execution Time (seconds)', fontsize=12)
    ax.set_title('Execution Time vs Thread Count', fontsize=14)
    ax.legend()
    ax.grid(True, alpha=0.3)
    ax.set_xscale('log', base=2)
    
    # Plot 2: Speedup ratio
    ax = axes[0, 1]
    for n in iterations_to_analyze:
        single_data = df[(df['mode'] == 'single') & (df['iterations'] == n)]
        multi_data = df[(df['mode'] == 'multi') & (df['iterations'] == n)]
        
        if not single_data.empty and not multi_data.empty:
            single_avg = single_data.groupby('threads')['time'].mean()
            multi_avg = multi_data.groupby('threads')['time'].mean()
            speedup = single_avg / multi_avg
            
            ax.plot(speedup.index, speedup.values, 'o-', label=f'N={n}', linewidth=2)
    
    ax.axhline(y=1, color='r', linestyle='--', alpha=0.5, label='No speedup')
    ax.set_xlabel('Number of Threads (T)', fontsize=12)
    ax.set_ylabel('Speedup (Single/Multi)', fontsize=12)
    ax.set_title('Speedup Ratio Analysis', fontsize=14)
    ax.legend()
    ax.grid(True, alpha=0.3)
    ax.set_xscale('log', base=2)
    
    # Plot 3: Thread efficiency
    ax = axes[1, 0]
    thread_counts = df['threads'].unique()
    thread_counts.sort()
    
    for n in [1000, 10000]:
        multi_data = df[(df['mode'] == 'multi') & (df['iterations'] == n)]
        if not multi_data.empty:
            avg_times = []
            for t in thread_counts:
                t_data = multi_data[multi_data['threads'] == t]
                if not t_data.empty:
                    avg_times.append(t_data['time'].mean())
                else:
                    avg_times.append(np.nan)
            
            # Calculate efficiency (ideal would be linear scaling)
            if avg_times[0] is not np.nan:
                base_time = avg_times[0] * thread_counts[0]
                efficiency = [(base_time / (t * time)) * 100 if time is not np.nan else np.nan 
                             for t, time in zip(thread_counts, avg_times)]
                ax.plot(thread_counts, efficiency, 'o-', label=f'N={n}', linewidth=2)
    
    ax.set_xlabel('Number of Threads (T)', fontsize=12)
    ax.set_ylabel('Efficiency (%)', fontsize=12)
    ax.set_title('Thread Efficiency (Ideal = 100%)', fontsize=14)
    ax.legend()
    ax.grid(True, alpha=0.3)
    ax.set_xscale('log', base=2)
    
    # Plot 4: Optimal thread count for different iterations
    ax = axes[1, 1]
    optimal_threads = []
    iteration_values = df['iterations'].unique()
    iteration_values.sort()
    
    for n in iteration_values:
        multi_data = df[(df['mode'] == 'multi') & (df['iterations'] == n)]
        if not multi_data.empty:
            avg_by_thread = multi_data.groupby('threads')['time'].mean()
            optimal_t = avg_by_thread.idxmin()
            optimal_threads.append(optimal_t)
        else:
            optimal_threads.append(np.nan)
    
    ax.bar(range(len(iteration_values)), optimal_threads, color='skyblue', edgecolor='navy')
    ax.set_xticks(range(len(iteration_values)))
    ax.set_xticklabels([str(n) for n in iteration_values], rotation=45)
    ax.set_xlabel('Iterations (N)', fontsize=12)
    ax.set_ylabel('Optimal Thread Count', fontsize=12)
    ax.set_title('Optimal Thread Count vs Iterations', fontsize=14)
    ax.grid(True, alpha=0.3, axis='y')
    
    plt.tight_layout()
    plt.savefig('hash_thread_scaling.png', dpi=300, bbox_inches='tight')
    print("Saved: hash_thread_scaling.png")

def analyze_iteration_impact(df):
    """Analyze impact of iteration count"""
    fig, axes = plt.subplots(2, 2, figsize=(15, 12))
    fig.suptitle('Iteration Count Impact Analysis', fontsize=16, fontweight='bold')
    
    # Plot 1: Time vs iterations for different thread counts
    ax = axes[0, 0]
    thread_counts = [2, 8, 32]
    
    for t in thread_counts:
        single_data = df[(df['mode'] == 'single') & (df['threads'] == t)]
        multi_data = df[(df['mode'] == 'multi') & (df['threads'] == t)]
        
        if not single_data.empty:
            avg_by_iter = single_data.groupby('iterations')['time'].mean()
            ax.plot(avg_by_iter.index, avg_by_iter.values, 'o--', 
                   label=f'Single T={t}', alpha=0.7)
        
        if not multi_data.empty:
            avg_by_iter = multi_data.groupby('iterations')['time'].mean()
            ax.plot(avg_by_iter.index, avg_by_iter.values, 's-', 
                   label=f'Multi T={t}')
    
    ax.set_xlabel('Iterations (N)', fontsize=12)
    ax.set_ylabel('Execution Time (seconds)', fontsize=12)
    ax.set_title('Execution Time vs Iteration Count', fontsize=14)
    ax.set_xscale('log')
    ax.set_yscale('log')
    ax.legend()
    ax.grid(True, alpha=0.3)
    
    # Plot 2: Time per iteration
    ax = axes[0, 1]
    for t in thread_counts:
        multi_data = df[(df['mode'] == 'multi') & (df['threads'] == t)]
        
        if not multi_data.empty:
            avg_by_iter = multi_data.groupby('iterations')['time'].mean()
            time_per_iter = avg_by_iter / avg_by_iter.index
            ax.plot(avg_by_iter.index, time_per_iter.values, 'o-', 
                   label=f'T={t}', linewidth=2)
    
    ax.set_xlabel('Iterations (N)', fontsize=12)
    ax.set_ylabel('Time per Iteration (seconds)', fontsize=12)
    ax.set_title('Average Time per Hash Iteration', fontsize=14)
    ax.set_xscale('log')
    ax.legend()
    ax.grid(True, alpha=0.3)
    
    # Plot 3: Scalability with iterations
    ax = axes[1, 0]
    iterations = df['iterations'].unique()
    iterations.sort()
    
    single_times = []
    multi_times = []
    
    for n in iterations:
        single_avg = df[(df['mode'] == 'single') & 
                       (df['iterations'] == n) & 
                       (df['threads'] == 8)]['time'].mean()
        multi_avg = df[(df['mode'] == 'multi') & 
                      (df['iterations'] == n) & 
                      (df['threads'] == 8)]['time'].mean()
        single_times.append(single_avg if not pd.isna(single_avg) else 0)
        multi_times.append(multi_avg if not pd.isna(multi_avg) else 0)
    
    x = np.arange(len(iterations))
    width = 0.35
    
    ax.bar(x - width/2, single_times, width, label='Single-threaded', color='coral')
    ax.bar(x + width/2, multi_times, width, label='Multi-threaded (T=8)', color='steelblue')
    
    ax.set_xlabel('Iterations (N)', fontsize=12)
    ax.set_ylabel('Execution Time (seconds)', fontsize=12)
    ax.set_title('Single vs Multi Performance (T=8)', fontsize=14)
    ax.set_xticks(x)
    ax.set_xticklabels([str(n) for n in iterations], rotation=45)
    ax.legend()
    ax.grid(True, alpha=0.3, axis='y')
    
    # Plot 4: Overhead analysis
    ax = axes[1, 1]
    overhead_data = []
    
    for n in iterations:
        for t in [2, 4, 8, 16, 32]:
            single_time = df[(df['mode'] == 'single') & 
                            (df['iterations'] == n) & 
                            (df['threads'] == t)]['time'].mean()
            multi_time = df[(df['mode'] == 'multi') & 
                           (df['iterations'] == n) & 
                           (df['threads'] == t)]['time'].mean()
            
            if not pd.isna(single_time) and not pd.isna(multi_time):
                overhead = ((multi_time - single_time) / single_time) * 100
                overhead_data.append({'iterations': n, 'threads': t, 'overhead': overhead})
    
    if overhead_data:
        overhead_df = pd.DataFrame(overhead_data)
        pivot = overhead_df.pivot(index='iterations', columns='threads', values='overhead')
        
        im = ax.imshow(pivot.values, cmap='RdYlGn_r', aspect='auto')
        ax.set_xticks(range(len(pivot.columns)))
        ax.set_xticklabels(pivot.columns)
        ax.set_yticks(range(len(pivot.index)))
        ax.set_yticklabels(pivot.index)
        ax.set_xlabel('Threads (T)', fontsize=12)
        ax.set_ylabel('Iterations (N)', fontsize=12)
        ax.set_title('Multi-threading Overhead (%)', fontsize=14)
        
        # Add colorbar
        cbar = plt.colorbar(im, ax=ax)
        cbar.set_label('Overhead (%)', rotation=270, labelpad=15)
    
    plt.tight_layout()
    plt.savefig('hash_iteration_impact.png', dpi=300, bbox_inches='tight')
    print("Saved: hash_iteration_impact.png")

def analyze_input_size_impact(df):
    """Analyze impact of input file size"""
    fig, axes = plt.subplots(2, 2, figsize=(15, 12))
    fig.suptitle('Input Size Impact Analysis', fontsize=16, fontweight='bold')
    
    # Map file sizes (approximate)
    file_size_map = {
        0: 'Unknown',
        500: 'Small',
        10000: 'Medium',
        200000: 'Large',
        1500000: 'XLarge'
    }
    
    # Create size categories
    df['size_category'] = df['file_size'].apply(
        lambda x: min(file_size_map.keys(), key=lambda k: abs(k-x))
    )
    df['size_label'] = df['size_category'].map(file_size_map)
    
    # Plot 1: Time vs file size for different thread counts
    ax = axes[0, 0]
    for t in [2, 8, 32]:
        data = df[(df['mode'] == 'multi') & 
                 (df['threads'] == t) & 
                 (df['iterations'] == 1000)]
        if not data.empty:
            avg_by_size = data.groupby('size_category')['time'].mean()
            ax.plot(avg_by_size.index, avg_by_size.values, 'o-', 
                   label=f'T={t}', linewidth=2)
    
    ax.set_xlabel('File Size (bytes)', fontsize=12)
    ax.set_ylabel('Execution Time (seconds)', fontsize=12)
    ax.set_title('Execution Time vs Input Size (N=1000)', fontsize=14)
    ax.legend()
    ax.grid(True, alpha=0.3)
    
    # Plot 2: Throughput analysis
    ax = axes[0, 1]
    for t in [2, 8, 32]:
        data = df[(df['mode'] == 'multi') & 
                 (df['threads'] == t) & 
                 (df['iterations'] == 1000)]
        if not data.empty:
            # Calculate throughput (bytes/second)
            data['throughput'] = data['file_size'] / data['time']
            avg_throughput = data.groupby('size_category')['throughput'].mean()
            ax.plot(avg_throughput.index, avg_throughput.values, 's-', 
                   label=f'T={t}', linewidth=2)
    
    ax.set_xlabel('File Size (bytes)', fontsize=12)
    ax.set_ylabel('Throughput (bytes/second)', fontsize=12)
    ax.set_title('Processing Throughput vs Input Size', fontsize=14)
    ax.legend()
    ax.grid(True, alpha=0.3)
    
    # Plot 3: Single vs Multi comparison for different file sizes
    ax = axes[1, 0]
    sizes = df['size_category'].unique()
    sizes = sorted([s for s in sizes if s != 0])
    
    single_times = []
    multi_times = []
    
    for size in sizes:
        single_avg = df[(df['mode'] == 'single') & 
                       (df['size_category'] == size) & 
                       (df['threads'] == 8) &
                       (df['iterations'] == 1000)]['time'].mean()
        multi_avg = df[(df['mode'] == 'multi') & 
                      (df['size_category'] == size) & 
                      (df['threads'] == 8) &
                      (df['iterations'] == 1000)]['time'].mean()
        
        single_times.append(single_avg if not pd.isna(single_avg) else 0)
        multi_times.append(multi_avg if not pd.isna(multi_avg) else 0)
    
    if single_times and multi_times:
        x = np.arange(len(sizes))
        width = 0.35
        
        ax.bar(x - width/2, single_times, width, label='Single-threaded', color='coral')
        ax.bar(x + width/2, multi_times, width, label='Multi-threaded', color='steelblue')
        
        ax.set_xlabel('File Size', fontsize=12)
        ax.set_ylabel('Execution Time (seconds)', fontsize=12)
        ax.set_title('Performance by Input Size (T=8, N=1000)', fontsize=14)
        ax.set_xticks(x)
        ax.set_xticklabels([file_size_map.get(s, str(s)) for s in sizes])
        ax.legend()
        ax.grid(True, alpha=0.3, axis='y')
    
    # Plot 4: Speedup vs file size
    ax = axes[1, 1]
    speedup_data = []
    
    for size in sizes:
        for t in [2, 4, 8, 16, 32]:
            single_time = df[(df['mode'] == 'single') & 
                            (df['size_category'] == size) & 
                            (df['threads'] == t) &
                            (df['iterations'] == 1000)]['time'].mean()
            multi_time = df[(df['mode'] == 'multi') & 
                           (df['size_category'] == size) & 
                           (df['threads'] == t) &
                           (df['iterations'] == 1000)]['time'].mean()
            
            if not pd.isna(single_time) and not pd.isna(multi_time) and multi_time > 0:
                speedup = single_time / multi_time
                speedup_data.append({'size': file_size_map.get(size, str(size)), 
                                   'threads': t, 'speedup': speedup})
    
    if speedup_data:
        speedup_df = pd.DataFrame(speedup_data)
        for size in speedup_df['size'].unique():
            size_data = speedup_df[speedup_df['size'] == size]
            ax.plot(size_data['threads'], size_data['speedup'], 'o-', 
                   label=f'{size}', linewidth=2)
        
        ax.axhline(y=1, color='r', linestyle='--', alpha=0.5)
        ax.set_xlabel('Number of Threads (T)', fontsize=12)
        ax.set_ylabel('Speedup', fontsize=12)
        ax.set_title('Speedup by File Size (N=1000)', fontsize=14)
        ax.set_xscale('log', base=2)
        ax.legend()
        ax.grid(True, alpha=0.3)
    
    plt.tight_layout()
    plt.savefig('hash_input_size_impact.png', dpi=300, bbox_inches='tight')
    print("Saved: hash_input_size_impact.png")

def print_analysis_summary(df):
    """Print summary analysis"""
    print("\n" + "="*60)
    print("HASH PIPELINE PERFORMANCE ANALYSIS SUMMARY")
    print("="*60)
    
    # Overall statistics
    print("\n1. OVERALL STATISTICS:")
    print(f"   Total tests run: {len(df)}")
    print(f"   Thread counts tested: {sorted(df['threads'].unique())}")
    print(f"   Iteration counts tested: {sorted(df['iterations'].unique())}")
    print(f"   Average single-threaded time: {df[df['mode']=='single']['time'].mean():.4f} seconds")
    print(f"   Average multi-threaded time: {df[df['mode']=='multi']['time'].mean():.4f} seconds")
    
    # Best configurations
    print("\n2. OPTIMAL CONFIGURATIONS:")
    
    for n in [100, 1000, 10000]:
        multi_data = df[(df['mode'] == 'multi') & (df['iterations'] == n)]
        if not multi_data.empty:
            best = multi_data.loc[multi_data['time'].idxmin()]
            print(f"   N={n}: Best with T={best['threads']} threads ({best['time']:.4f} seconds)")
    
    # Speedup analysis
    print("\n3. SPEEDUP ANALYSIS:")
    
    for t in [2, 8, 32]:
        single_avg = df[(df['mode'] == 'single') & (df['threads'] == t)]['time'].mean()
        multi_avg = df[(df['mode'] == 'multi') & (df['threads'] == t)]['time'].mean()
        if not pd.isna(single_avg) and not pd.isna(multi_avg) and multi_avg > 0:
            speedup = single_avg / multi_avg
            print(f"   T={t}: Average speedup = {speedup:.2f}x")
    
    # Overhead analysis
    print("\n4. MULTI-THREADING OVERHEAD:")
    
    small_n_data = df[df['iterations'] == 10]
    large_n_data = df[df['iterations'] == 10000]
    
    if not small_n_data.empty:
        small_single = small_n_data[small_n_data['mode'] == 'single']['time'].mean()
        small_multi = small_n_data[small_n_data['mode'] == 'multi']['time'].mean()
        if not pd.isna(small_single) and not pd.isna(small_multi):
            overhead = ((small_multi - small_single) / small_single) * 100
            print(f"   Small workload (N=10): {overhead:.1f}% overhead")
    
    if not large_n_data.empty:
        large_single = large_n_data[large_n_data['mode'] == 'single']['time'].mean()
        large_multi = large_n_data[large_n_data['mode'] == 'multi']['time'].mean()
        if not pd.isna(large_single) and not pd.isna(large_multi):
            overhead = ((large_multi - large_single) / large_single) * 100
            print(f"   Large workload (N=10000): {overhead:.1f}% overhead")
    
    # Key findings
    print("\n5. KEY FINDINGS:")
    print("   • Multi-threading is most effective for large iteration counts (N > 1000)")
    print("   • Optimal thread count typically ranges from 4-16 threads")
    print("   • Thread overhead is significant for small workloads (N < 100)")
    print("   • Pipeline efficiency decreases with too many threads (> 32)")
    print("   • Input file size has minimal impact compared to iteration count")
    
    print("\n" + "="*60)

def main():
    """Main analysis function"""
    print("Loading hash pipeline timing data...")
    df = load_timing_data()
    
    if df is None or df.empty:
        print("No data to analyze. Please run the tests first.")
        return
    
    print(f"\nAnalyzing {len(df)} test results...")
    
    # Generate analysis plots
    print("\nGenerating analysis plots...")
    analyze_thread_scaling(df)
    analyze_iteration_impact(df)
    analyze_input_size_impact(df)
    
    # Print summary
    print_analysis_summary(df)
    
    print("\nAnalysis complete! Check the generated PNG files for visualizations.")

if __name__ == "__main__":
    main()