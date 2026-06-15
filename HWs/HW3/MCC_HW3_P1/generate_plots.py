import pandas as pd
import matplotlib.pyplot as plt
import numpy as np

# --- Data from your CSV files ---
# I've aggregated the data you provided into a single structure.
data = {
    'set1': {
        'threads': [1, 2, 4, 8, 16, 32],
        'throughput_input_per_sec': [2856922.47, 5516701.75, 10146507.09, 12821406.62, 11843482.46, 13549301.71],
        'throughput_mbytes_per_sec': [144.12, 278.30, 511.85, 646.79, 597.46, 683.51],
        'throughput_match_per_sec': [1489965.06, 2877114.43, 5291687.55, 6686722.55, 6176707.72, 7066340.22]
    },
    'set2': {
        'threads': [1, 2, 4, 8, 16, 32],
        'throughput_input_per_sec': [2556243.75, 5264683.61, 9861071.89, 13509360.30, 13872182.83, 13736161.56],
        'throughput_mbytes_per_sec': [121.43, 250.08, 468.41, 641.71, 658.95, 652.49],
        'throughput_match_per_sec': [1998958.33, 4116932.57, 7711264.54, 10564191.41, 10847915.19, 10741547.85]
    },
    'set3': {
        'threads': [1, 2, 4, 8, 16, 32],
        'throughput_input_per_sec': [3022902.07, 5902884.27, 11061350.40, 15114373.30, 15074287.98, 15640370.57],
        'throughput_mbytes_per_sec': [161.30, 314.97, 590.23, 806.49, 804.36, 834.56],
        'throughput_match_per_sec': [788316.94, 1539363.01, 2884595.55, 3941548.94, 3931095.43, 4078719.30]
    }
}

# Convert data to pandas DataFrames for easier handling
dfs = {name: pd.DataFrame(d) for name, d in data.items()}

# --- Plotting Configuration ---
plt.style.use('seaborn-v0_8-whitegrid')
markers = {'set1': 'o', 'set2': 's', 'set3': '^'}
colors = {'set1': 'blue', 'set2': 'red', 'set3': 'green'}
plot_dpi = 300

def setup_plot(ax, title, ylabel):
    """A helper function to set up common plot properties."""
    ax.set_title(title, fontsize=14, fontweight='bold')
    ax.set_xlabel("Thread Count", fontsize=12)
    ax.set_ylabel(ylabel, fontsize=12)
    ax.set_xscale('log', base=2)
    ax.set_xticks([1, 2, 4, 8, 16, 32])
    ax.get_xaxis().set_major_formatter(plt.ScalarFormatter())
    ax.legend()
    ax.tick_params(axis='both', which='major', labelsize=10)

# --- Plot 1: Input Throughput ---
def plot_input_throughput():
    fig, ax = plt.subplots(figsize=(10, 6))
    for name, df in dfs.items():
        # Convert to millions for better readability
        y_values = df['throughput_input_per_sec'] / 1_000_000
        ax.plot(df['threads'], y_values,
                marker=markers[name], color=colors[name], label=name)
        
    setup_plot(ax, "Input Throughput vs. Thread Count", "Million Inputs / sec")
    plt.tight_layout()
    plt.savefig("input_throughput.png", dpi=plot_dpi)
    print("Saved input_throughput.png")

# --- Plot 2: Data Throughput (MBytes/sec) ---
def plot_mbytes_throughput():
    fig, ax = plt.subplots(figsize=(10, 6))
    for name, df in dfs.items():
        ax.plot(df['threads'], df['throughput_mbytes_per_sec'],
                marker=markers[name], color=colors[name], label=name)
        
    setup_plot(ax, "Data Throughput vs. Thread Count", "MBytes / sec")
    plt.tight_layout()
    plt.savefig("mbytes_throughput.png", dpi=plot_dpi)
    print("Saved mbytes_throughput.png")

# --- Plot 3: Match Throughput ---
def plot_match_throughput():
    fig, ax = plt.subplots(figsize=(10, 6))
    for name, df in dfs.items():
        # Convert to millions
        y_values = df['throughput_match_per_sec'] / 1_000_000
        ax.plot(df['threads'], y_values,
                marker=markers[name], color=colors[name], label=name)
        
    setup_plot(ax, "Match Throughput vs. Thread Count", "Million Matches / sec")
    plt.tight_layout()
    plt.savefig("match_throughput.png", dpi=plot_dpi)
    print("Saved match_throughput.png")

# --- Plot 4: Latency ---
def plot_latency():
    fig, ax = plt.subplots(figsize=(10, 6))
    for name, df in dfs.items():
        # Latency = 1 / throughput. Convert to microseconds for a better scale.
        latency_us = (1 / df['throughput_input_per_sec']) * 1_000_000
        ax.plot(df['threads'], latency_us,
                marker=markers[name], color=colors[name], label=name)
        
    ax.set_yscale('log') # Latency is best viewed on a log scale
    setup_plot(ax, "Processing Latency vs. Thread Count", "Latency (µs/line)")
    ax.get_yaxis().set_major_formatter(plt.ScalarFormatter()) # Ensure y-axis numbers are not in scientific notation

    plt.tight_layout()
    plt.savefig("latency.png", dpi=plot_dpi)
    print("Saved latency.png")


# --- Main Execution ---
if __name__ == "__main__":
    plot_input_throughput()
    plot_mbytes_throughput()
    plot_match_throughput()
    plot_latency()
    print("\nAll plots have been generated and saved as PNG files.")
