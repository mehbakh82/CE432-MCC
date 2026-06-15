#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <chrono>
#include <numeric>
#include <algorithm>
#include <iomanip> // For std::setprecision

// cuDF headers
#include <cudf/column/column_view.hpp>
#include <cudf/strings/strings_column_view.hpp>
#include <cudf/strings/contains.hpp>
#include <cudf/table/table_view.hpp>
#include <cudf/utilities/export.hpp>
#include <cudf/io/csv.hpp>
#include <cudf/io/readers.hpp> // For reading options
#include <cudf/scalar/scalar_factories.hpp> // For string_scalar
#include <rmm/mr/device/cuda_memory_resource.hpp> // For memory management

// Helper to check for CUDA errors
#define CUDA_CHECK(call)                                                    \
  do {                                                                      \
    cudaError_t const err = call;                                           \
    if (err != cudaSuccess) {                                               \
      fprintf(stderr, "CUDA error in %s at line %d: %s\n", __FILE__, __LINE__, \
              cudaGetErrorString(err));                                     \
      exit(EXIT_FAILURE);                                                   \
    }                                                                       \
  } while (0)

// Structures for host data (same as CPU version)
struct RegexPatterns {
    std::vector<std::string> expressions;
    std::vector<unsigned int> ids;
};

struct InputData {
    std::vector<std::string> lines;
    size_t total_bytes = 0;
};

// Loads regex patterns from a file
bool load_patterns(const std::string& filename, RegexPatterns& patterns) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening patterns file: " << filename << std::endl;
        return false;
    }
    std::string line;
    unsigned int id = 0;
    while (std::getline(file, line)) {
        if (!line.empty()) {
            patterns.expressions.push_back(line);
            patterns.ids.push_back(id++);
        }
    }
    std::cout << "Loaded " << patterns.expressions.size() << " patterns from " << filename << std::endl;
    return true;
}

// Loads input data from a file
bool load_input_data(const std::string& filename, InputData& data) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening input file: " << filename << std::endl;
        return false;
    }
    std::string line;
    while (std::getline(file, line)) {
        data.lines.push_back(line);
        data.total_bytes += line.length();
    }
    double mb = data.total_bytes / (1024.0 * 1024.0);
    std::cout << "Loaded " << data.lines.size() << " lines (" << std::fixed << std::setprecision(2) << mb << " MB) from " << filename << std::endl;
    return true;
}

// Writes the final match results to a file
void write_match_results(const std::string& output_file, const std::vector<std::vector<unsigned int>>& results) {
    std::ofstream file(output_file);
    if (!file.is_open()) {
        std::cerr << "Error opening output file: " << output_file << std::endl;
        return;
    }
    for (const auto& line_matches : results) {
        if (!line_matches.empty()) {
            for (size_t i = 0; i < line_matches.size(); ++i) {
                file << line_matches[i] << (i == line_matches.size() - 1 ? "" : ",");
            }
        }
        file << "\n";
    }
    std::cout << "Match results written to " << output_file << std::endl;
}

// Generates the dataset name from the input file path
std::string get_dataset_name(const std::string& input_file) {
    size_t last_slash = input_file.find_last_of("/\\");
    std::string filename = (last_slash == std::string::npos) ? input_file : input_file.substr(last_slash + 1);
    size_t last_dot = filename.find_last_of(".");
    return (last_dot == std::string::npos) ? filename : filename.substr(0, last_dot);
}

// Writes the performance metrics to the correctly named CSV file for GPU
void write_performance_csv(
    const std::string& dataset_name,
    const std::string& matcher_name,
    double total_time_sec,
    size_t total_lines,
    size_t total_bytes,
    size_t total_matches)
{
    std::string student_id = "400104801"; // YOUR STUDENT ID
    std::string csv_filename = "Results_HW3_MCC_030402_" + student_id + 
                               "_GPU_" + dataset_name + "_" + 
                               matcher_name + ".csv";

    std::ofstream file(csv_filename);
    if (!file.is_open()) {
        std::cerr << "Error opening CSV file: " << csv_filename << std::endl;
        return;
    }
    double throughput_input_per_sec = (total_time_sec > 0) ? total_lines / total_time_sec : 0;
    double throughput_mbytes_per_sec = (total_time_sec > 0) ? (total_bytes / (1024.0 * 1024.0)) / total_time_sec : 0;
    double throughput_match_per_sec = (total_time_sec > 0) ? total_matches / total_time_sec : 0;
    double latency_ms = (total_lines > 0) ? (total_time_sec * 1000.0) / total_lines : 0;

    file << "matcher_name,throughput_input_per_sec,throughput_mbytes_per_sec,throughput_match_per_sec,latency\n";
    file << std::fixed << std::setprecision(2)
         << matcher_name << ","
         << throughput_input_per_sec << ","
         << throughput_mbytes_per_sec << ","
         << throughput_match_per_sec << ","
         << latency_ms << "\n";
    std::cout << "Performance metrics written to " << csv_filename << std::endl;
}

int main(int argc, char *argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <patterns_file> <input_file>" << std::endl;
        return 1;
    }

    std::string patterns_file = argv[1];
    std::string input_file = argv[2];

    // Load data on the Host (CPU)
    RegexPatterns patterns;
    if (!load_patterns(patterns_file, patterns)) return 1;

    InputData input_data;
    if (!load_input_data(input_file, input_data)) return 1;

    // --- GPU Processing Starts Here ---
    std::cout << "\nStarting GPU processing with cuDF..." << std::endl;

    // The timer starts BEFORE memory transfers and ends AFTER results are back
    auto start_time = std::chrono::high_resolution_clock::now();
    
    // 1. Create a cuDF strings column on the GPU from the host data (H2D Transfer)
    cudf::strings_column_view device_input_lines(
      cudf::string_to_device_column(input_data.lines));

    // Store results from each pattern search
    std::vector<std::unique_ptr<cudf::column>> device_results;

    // 2. Loop through patterns and execute regex matching on the GPU
    for (const auto& pat : patterns.expressions) {
        cudf::string_scalar pattern_scalar(pat);
        auto result_col = cudf::strings::contains_re(device_input_lines, pattern_scalar);
        device_results.push_back(std::move(result_col));
    }
    
    // Make sure all GPU kernels are finished before stopping the clock
    CUDA_CHECK(cudaDeviceSynchronize());

    // 3. Bring results back from GPU to CPU (D2H Transfer)
    std::vector<std::vector<bool>> host_results(patterns.expressions.size());
    for(size_t i = 0; i < device_results.size(); ++i) {
        cudf::column_view bool_view = device_results[i]->view();
        // This is a simplified D2H transfer for a boolean column.
        std::vector<bool> current_pattern_matches(bool_view.size());
        // A more direct method might exist, but this is clear and functional
        cudaMemcpy(current_pattern_matches.data(), bool_view.data<bool>(), bool_view.size() * sizeof(bool), cudaMemcpyDeviceToHost);
        host_results[i] = current_pattern_matches;
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    // --- GPU Processing Ends Here ---
    
    std::chrono::duration<double> total_duration = end_time - start_time;

    // 4. Post-process results on the CPU to generate the required output format
    std::cout << "Post-processing results on CPU..." << std::endl;
    std::vector<std::vector<unsigned int>> final_matches(input_data.lines.size());
    size_t total_matches = 0;

    for (size_t pattern_idx = 0; pattern_idx < host_results.size(); ++pattern_idx) {
        for (size_t line_idx = 0; line_idx < host_results[pattern_idx].size(); ++line_idx) {
            if (host_results[pattern_idx][line_idx]) {
                final_matches[line_idx].push_back(patterns.ids[pattern_idx]);
                total_matches++;
            }
        }
    }
    // Sort each line's matches for consistent output
    for(auto& v : final_matches) {
        std::sort(v.begin(), v.end());
    }

    std::cout << "\nGPU Processing Time: " << std::fixed << std::setprecision(3) << total_duration.count() << " sec"
              << ", Total Matches: " << total_matches << std::endl;

    // 5. Write output files
    std::string dataset_name = get_dataset_name(input_file);
    std::string output_match_file = "matches_GPU_" + dataset_name + ".txt";
    write_match_results(output_match_file, final_matches);
    write_performance_csv(dataset_name, "cudf-rapids", total_duration.count(), input_data.lines.size(), input_data.total_bytes, total_matches);

    std::cout << "\nGPU processing complete!" << std::endl;
    return 0;
}

