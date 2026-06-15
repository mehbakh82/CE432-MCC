#!/usr/bin/env python3
import os
import re
import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
import glob

# Constants
DATA_SIZES = ["150K", "300K", "600K"]
TABLE_SIZE_FACTORS = [3, 4, 5]  # Multipliers for table size relative to unique data
THREAD_COUNTS = [0, 1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048]

def parse_result_file(filename):
    """Parse a result file and extract execution times and collision counts for each action."""
    actions = []
    
    try:
        with open(filename, 'r') as f:
            content = f.read()
            
            # Split by Actions to get each operation's data
            sections = content.split('Actions:')
            
            for section in sections[1:]:  # Skip the first empty split
                lines = section.strip().split('\n')
                if len(lines) >= 3:
                    action_type = lines[0].strip()
                    
                    # Extract execution time
                    time_match = re.search(r'ExecutionTime: ([\d.]+) ms', lines[1])
                    time_ms = float(time_match.group(1)) if time_match else None
                    
                    # Extract collision count
                    collision_match = re.search(r'NumberOfHandledCollision: (\d+)', lines[2])
                    collisions = int(collision_match.group(1)) if collision_match else None
                    
                    if time_ms is not None and collisions is not None:
                        actions.append({
                            'action': action_type,
                            'time_ms': time_ms,
                            'collisions': collisions
                        })
    except Exception as e:
        print(f"Error parsing {filename}: {e}")
    
    return actions

def extract_params_from_filename(filename):
    """Extract data size, thread count, table size, and flow from filename."""
    filename = os.path.basename(filename)
    
    # Pattern: Results_HW2_MCC_030402_400104801_DATASIZE_THREADS_TSIZE_FLOW.txt
    pattern = r'Results_HW2_MCC_030402_400104801_(\d+K)_(\d+)_(\d+K)_(.+)\.txt'
    match = re.match(pattern, filename)
    
    if match:
        data_size = match.group(1)
        thread_count = int(match.group(2))
        table_size = match.group(3)
        flow = match.group(4)
        return data_size, thread_count, table_size, flow
    
    return None, None, None, None

def collect_results(result_dir="results"):
    """Collect all results from the result files."""
    data = []
    
    # Find all result files
    result_files = glob.glob(os.path.join(result_dir, "Results_HW2_*.txt"))
    
    if not result_files:
        print(f"Warning: No result files found in '{result_dir}' directory.")
        return pd.DataFrame(data)
    
    for file in result_files:
        data_size, thread_count, table_size, flow = extract_params_from_filename(file)
        
        if data_size and thread_count is not None and table_size and flow:
            actions = parse_result_file(file)
            
            # Calculate totals for the entire flow
            total_time = sum(action['time_ms'] for action in actions)
            total_collisions = sum(action['collisions'] for action in actions)
            
            # Add aggregate data
            data.append({
                'data_size': data_size,
                'thread_count': thread_count,
                'table_size': table_size,
                'flow': flow,
                'total_time_ms': total_time,
                'total_collisions': total_collisions,
                'num_actions': len(actions)
            })
            
            # Add individual action data
            for i, action in enumerate(actions):
                data.append({
                    'data_size': data_size,
                    'thread_count': thread_count,
                    'table_size': table_size,
                    'flow': flow,
                    'action_index': i,
                    'action_type': action['action'],
                    'action_time_ms': action['time_ms'],
                    'action_collisions': action['collisions']
                })
    
    return pd.DataFrame(data)

def plot_execution_time_by_threads(df, output_dir="plots"):
    """Generate execution time plots for different thread counts."""
    os.makedirs(output_dir, exist_ok=True)
    
    # Filter for aggregate data only
    aggregate_df = df[df['total_time_ms'].notna()]
    
    for data_size in DATA_SIZES:
        for table_factor in TABLE_SIZE_FACTORS:
            # Calculate the actual table size
            unique_count = int(data_size.replace('K', '')) * 1000 // 5
            table_size = f"{unique_count * table_factor // 1000}K"
            
            # Filter data for this combination
            filtered_df = aggregate_df[(aggregate_df['data_size'] == data_size) & 
                                     (aggregate_df['table_size'] == table_size)]
            
            if filtered_df.empty:
                print(f"No data for {data_size} with table size {table_size}")
                continue
            
            # Sort by thread count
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
            plt.bar(x_labels, filtered_df['total_time_ms'], color=plt.cm.tab10.colors)
            
            plt.title(f'Total Execution Time Analysis for {data_size} Data with Table Size {table_factor}x Capacity\n'
                     f'(Flow: insert-insert-delete-insert)', fontsize=14)
            plt.xlabel('Thread Configuration', fontsize=12)
            plt.ylabel('Total Execution Time (ms)', fontsize=12)
            plt.grid(axis='y', linestyle='--', alpha=0.7)
            
            # Adjust layout and save
            plt.tight_layout()
            plt.savefig(os.path.join(output_dir, f'total_exec_time_{data_size}_table_{table_factor}x.png'))
            plt.close()

def plot_collision_by_threads(df, output_dir="plots"):
    """Generate collision count plots for different thread counts."""
    os.makedirs(output_dir, exist_ok=True)
    
    # Filter for aggregate data only
    aggregate_df = df[df['total_collisions'].notna()]
    
    for data_size in DATA_SIZES:
        for table_factor in TABLE_SIZE_FACTORS:
            # Calculate the actual table size
            unique_count = int(data_size.replace('K', '')) * 1000 // 5
            table_size = f"{unique_count * table_factor // 1000}K"
            
            # Filter data for this combination
            filtered_df = aggregate_df[(aggregate_df['data_size'] == data_size) & 
                                     (aggregate_df['table_size'] == table_size)]
            
            if filtered_df.empty:
                print(f"No data for {data_size} with table size {table_size}")
                continue
            
            # Sort by thread count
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
            plt.bar(x_labels, filtered_df['total_collisions'], color=plt.cm.tab10.colors)
            
            plt.title(f'Total Collision Analysis for {data_size} Data with Table Size {table_factor}x Capacity\n'
                     f'(Flow: insert-insert-delete-insert)', fontsize=14)
            plt.xlabel('Thread Configuration', fontsize=12)
            plt.ylabel('Total Collision Count', fontsize=12)
            plt.grid(axis='y', linestyle='--', alpha=0.7)
            
            # Adjust layout and save
            plt.tight_layout()
            plt.savefig(os.path.join(output_dir, f'total_collision_{data_size}_table_{table_factor}x.png'))
            plt.close()

def plot_action_breakdown(df, output_dir="plots"):
    """Generate plots showing execution time breakdown by action type."""
    os.makedirs(output_dir, exist_ok=True)
    
    # Filter for action data only
    action_df = df[df['action_type'].notna()]
    
    for data_size in DATA_SIZES:
        plt.figure(figsize=(12, 8))
        
        # Group by action type and thread count
        pivot_data = action_df[action_df['data_size'] == data_size].pivot_table(
            values='action_time_ms',
            index='thread_count',
            columns='action_type',
            aggfunc='mean'
        )
        
        if pivot_data.empty:
            continue
        
        # Create stacked bar chart
        ax = pivot_data.plot(kind='bar', stacked=True, figsize=(12, 8))
        
        plt.title(f'Execution Time Breakdown by Action Type for {data_size} Data', fontsize=14)
        plt.xlabel('Thread Count', fontsize=12)
        plt.ylabel('Execution Time (ms)', fontsize=12)
        plt.legend(title='Action Type', bbox_to_anchor=(1.05, 1), loc='upper left')
        plt.grid(axis='y', linestyle='--', alpha=0.7)
        
        plt.tight_layout()
        plt.savefig(os.path.join(output_dir, f'action_breakdown_{data_size}.png'))
        plt.close()

def main():
    # Check if results directory exists
    if not os.path.exists("results"):
        print("Warning: 'results' directory not found.")
        print("Make sure to run the main program to generate result files before running this script.")
        return
    
    # Collect results
    results_df = collect_results()
    
    if results_df.empty:
        print("No results found. Please run the main program to generate result files.")
        return
    
    # Create plots directory if it doesn't exist
    if not os.path.exists("plots"):
        os.makedirs("plots", exist_ok=True)
    
    # Generate plots
    plot_execution_time_by_threads(results_df)
    plot_collision_by_threads(results_df)
    plot_action_breakdown(results_df)
    
    print(f"Generated plots in the 'plots' directory.")
    
    # Analyze results for report
    aggregate_df = results_df[results_df['total_time_ms'].notna()]
    
    if not aggregate_df.empty:
        # Best thread count for execution time
        best_times = aggregate_df.groupby(['data_size', 'table_size'])['total_time_ms'].min().reset_index()
        best_configs = pd.merge(aggregate_df, best_times, on=['data_size', 'table_size', 'total_time_ms'])
        
        print("\nBest Thread Configurations by Data Size and Table Size:")
        for _, row in best_configs.iterrows():
            # Extract table factor from table_size
            data_size_num = int(row['data_size'].replace('K', '')) * 1000
            table_size_num = int(row['table_size'].replace('K', '')) * 1000
            unique_count = data_size_num // 5
            table_factor = table_size_num // unique_count
            
            print(f"Data Size: {row['data_size']}, Table Size: {table_factor}x, "
                  f"Best Thread Count: {row['thread_count']}, Time: {row['total_time_ms']:.2f} ms")
        
        # When multithreading becomes worse than single thread
        print("\nWhen Multithreading Becomes Worse than Single Thread:")
        for data_size in DATA_SIZES:
            for table_factor in TABLE_SIZE_FACTORS:
                unique_count = int(data_size.replace('K', '')) * 1000 // 5
                table_size = f"{unique_count * table_factor // 1000}K"
                
                subset = aggregate_df[(aggregate_df['data_size'] == data_size) & 
                                    (aggregate_df['table_size'] == table_size)].sort_values('thread_count')
                
                # Find single thread performance
                single_thread = subset[subset['thread_count'].isin([0, 1])]
                if not single_thread.empty:
                    single_thread_time = single_thread['total_time_ms'].iloc[0]
                    
                    # Find where multithreading becomes worse
                    worse_threads = subset[(subset['thread_count'] > 1) & 
                                         (subset['total_time_ms'] > single_thread_time)]
                    
                    if not worse_threads.empty:
                        first_worse = worse_threads.iloc[0]
                        print(f"Data Size: {data_size}, Table Size: {table_factor}x, "
                              f"Threads Become Worse at: {first_worse['thread_count']}, "
                              f"(ST: {single_thread_time:.2f} ms, MT: {first_worse['total_time_ms']:.2f} ms)")

if __name__ == "__main__":
    main()