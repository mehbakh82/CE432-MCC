#!/usr/bin/env python3
import os
import re
import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
import glob

# Constants
DATA_SIZES = ["150K", "300K", "600K"]
TABLE_SIZE_FACTORS = [2, 3, 4]  # Multipliers for table size relative to unique data
THREAD_COUNTS = [0, 1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048]  # Include 0 for single thread

def parse_result_file(filename):
    """Parse a result file and extract execution time and collision count."""
    time_ms = None
    collisions = None
    
    try:
        with open(filename, 'r') as f:
            content = f.read()
            
            # Extract execution time
            time_match = re.search(r'ExecutionTime: ([\d.]+) ms', content)
            if time_match:
                time_ms = float(time_match.group(1))
            
            # Extract collision count
            collision_match = re.search(r'NumberOfHandledCollision: (\d+)', content)
            if collision_match:
                collisions = int(collision_match.group(1))
    except Exception as e:
        print(f"Error parsing {filename}: {e}")
    
    return time_ms, collisions

def extract_params_from_filename(filename):
    """Extract data size, thread count, and table size from filename."""
    filename = os.path.basename(filename)
    
    # Pattern: Results_MCC_030402_400104801_DATASIZE_THREADS_TSIZE.txt
    pattern = r'Results_MCC_030402_400104801_(\d+K)_(\d+)_(\d+K).txt'
    match = re.match(pattern, filename)
    
    if match:
        data_size = match.group(1)
        thread_count = int(match.group(2))
        table_size = match.group(3)
        return data_size, thread_count, table_size
    
    return None, None, None

def collect_results(result_dir="results"):
    """Collect all results from the result files."""
    data = []
    
    # Find all result files
    result_files = glob.glob(os.path.join(result_dir, "Results_MCC_*.txt"))
    
    if not result_files:
        print(f"Warning: No result files found in '{result_dir}' directory.")
        print("Make sure the result files are in the correct location and follow the naming convention.")
        return pd.DataFrame(data)
    
    for file in result_files:
        data_size, thread_count, table_size = extract_params_from_filename(file)
        
        if data_size and thread_count is not None and table_size:
            time_ms, collisions = parse_result_file(file)
            
            if time_ms is not None and collisions is not None:
                data.append({
                    'data_size': data_size,
                    'thread_count': thread_count,
                    'table_size': table_size,
                    'execution_time_ms': time_ms,
                    'collisions': collisions
                })
            else:
                print(f"Warning: Could not parse values from {file}")
        else:
            print(f"Warning: Could not extract parameters from filename: {file}")
    
    return pd.DataFrame(data)

def plot_execution_time_by_threads(df, output_dir="plots"):
    """Generate execution time plots for different thread counts."""
    os.makedirs(output_dir, exist_ok=True)
    
    # For each data size and table size combination
    for data_size in DATA_SIZES:
        for table_factor in TABLE_SIZE_FACTORS:
            # Calculate the actual table size
            unique_count = int(data_size.replace('K', '')) * 1000 // 5
            table_size = f"{unique_count * table_factor // 1000}K"
            
            # Filter data for this combination
            filtered_df = df[(df['data_size'] == data_size) & (df['table_size'] == table_size)]
            
            if filtered_df.empty:
                print(f"No data for {data_size} with table size {table_size}")
                continue
            
            # Sort by thread count for proper plotting
            filtered_df = filtered_df.sort_values('thread_count')
            
            # Create the plot
            plt.figure(figsize=(10, 6))
            
            # Create x-axis labels
            x_labels = []
            for thread in filtered_df['thread_count']:
                if thread == 0 or thread == 1:
                    x_labels.append("Single Thread")
                else:
                    x_labels.append(f"Multi Thread\n({thread})")
            
            # Plot
            plt.bar(x_labels, filtered_df['execution_time_ms'], color=plt.cm.tab10.colors)
            
            # Use table factor (2x, 3x, 4x) in the title instead of absolute size
            plt.title(f'Execution Time Analysis with Threads for {data_size} Data with Table Size {table_factor}x Capacity',
                     fontsize=14)
            plt.xlabel('Thread Configuration', fontsize=12)
            plt.ylabel('Execution Time (ms)', fontsize=12)
            plt.grid(axis='y', linestyle='--', alpha=0.7)
            
            # Adjust layout and save
            plt.tight_layout()
            plt.savefig(os.path.join(output_dir, f'exec_time_{data_size}_table_{table_factor}x.png'))
            plt.close()

def plot_collision_by_threads(df, output_dir="plots"):
    """Generate collision count plots for different thread counts."""
    os.makedirs(output_dir, exist_ok=True)
    
    # For each data size and table size combination
    for data_size in DATA_SIZES:
        for table_factor in TABLE_SIZE_FACTORS:
            # Calculate the actual table size
            unique_count = int(data_size.replace('K', '')) * 1000 // 5
            table_size = f"{unique_count * table_factor // 1000}K"
            
            # Filter data for this combination
            filtered_df = df[(df['data_size'] == data_size) & (df['table_size'] == table_size)]
            
            if filtered_df.empty:
                print(f"No data for {data_size} with table size {table_size}")
                continue
            
            # Sort by thread count for proper plotting
            filtered_df = filtered_df.sort_values('thread_count')
            
            # Create the plot
            plt.figure(figsize=(10, 6))
            
            # Create x-axis labels
            x_labels = []
            for thread in filtered_df['thread_count']:
                if thread == 0 or thread == 1:
                    x_labels.append("Single Thread\n(ST)")
                else:
                    x_labels.append(f"Multi Thread\n({thread})")
            
            # Plot
            plt.bar(x_labels, filtered_df['collisions'], color=plt.cm.tab10.colors)
            
            # Use table factor (2x, 3x, 4x) in the title instead of absolute size
            plt.title(f'Collision Analysis with Threads for {data_size} Data with Table Size {table_factor}x Capacity',
                     fontsize=14)
            plt.xlabel('Thread Configuration', fontsize=12)
            plt.ylabel('collision count', fontsize=12)
            plt.grid(axis='y', linestyle='--', alpha=0.7)
            
            # Adjust layout and save
            plt.tight_layout()
            plt.savefig(os.path.join(output_dir, f'collision_{data_size}_table_{table_factor}x.png'))
            plt.close()

def main():
    # Check if results directory exists
    if not os.path.exists("results"):
        print("Warning: 'results' directory not found. Creating directory...")
        os.makedirs("results", exist_ok=True)
        print("Make sure to run the main program to generate result files before running this script.")
    
    # Collect results
    results_df = collect_results()
    
    if results_df.empty:
        print("No results found. Please run the main program to generate result files before running this script.")
        return
    
    # Create plots directory if it doesn't exist
    if not os.path.exists("plots"):
        os.makedirs("plots", exist_ok=True)
    
    # Generate plots
    plot_execution_time_by_threads(results_df)
    plot_collision_by_threads(results_df)
    
    print(f"Generated {len(DATA_SIZES) * len(TABLE_SIZE_FACTORS) * 2} plots in the 'plots' directory.")
    
    # Analyze results for report
    # Best thread count for execution time
    best_times = results_df.groupby(['data_size', 'table_size'])['execution_time_ms'].min().reset_index()
    best_configs = pd.merge(results_df, best_times, on=['data_size', 'table_size', 'execution_time_ms'])
    
    print("\nBest Thread Configurations by Data Size and Table Size:")
    for _, row in best_configs.iterrows():
        # Extract table factor from table_size
        data_size_num = int(row['data_size'].replace('K', '')) * 1000
        table_size_num = int(row['table_size'].replace('K', '')) * 1000
        unique_count = data_size_num // 5
        table_factor = table_size_num // unique_count
        
        print(f"Data Size: {row['data_size']}, Table Size: {table_factor}x, Best Thread Count: {row['thread_count']}, Time: {row['execution_time_ms']:.2f} ms")
    
    # When multithreading becomes worse than single thread
    print("\nWhen Multithreading Becomes Worse than Single Thread:")
    for data_size in DATA_SIZES:
        for table_factor in TABLE_SIZE_FACTORS:
            unique_count = int(data_size.replace('K', '')) * 1000 // 5
            table_size = f"{unique_count * table_factor // 1000}K"
            
            subset = results_df[(results_df['data_size'] == data_size) & 
                               (results_df['table_size'] == table_size)].sort_values('thread_count')
            
            # Find single thread performance
            single_thread = subset[subset['thread_count'].isin([0, 1])]
            if not single_thread.empty:
                single_thread_time = single_thread['execution_time_ms'].iloc[0]
                
                # Find where multithreading becomes worse
                worse_threads = subset[(subset['thread_count'] > 1) & 
                                       (subset['execution_time_ms'] > single_thread_time)]
                
                if not worse_threads.empty:
                    first_worse = worse_threads.iloc[0]
                    print(f"Data Size: {data_size}, Table Size: {table_factor}x, " +
                          f"Threads Become Worse at: {first_worse['thread_count']}, " +
                          f"(ST: {single_thread_time:.2f} ms, MT: {first_worse['execution_time_ms']:.2f} ms)")
                else:
                    print(f"Data Size: {data_size}, Table Size: {table_factor}x, " +
                          f"No thread count found where performance becomes worse than single-threaded.")

if __name__ == "__main__":
    main()