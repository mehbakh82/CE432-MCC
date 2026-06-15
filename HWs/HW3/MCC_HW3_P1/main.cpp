// main.cpp
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <chrono>
#include <thread>
#include <numeric>
#include <algorithm>
#include <atomic>
#include <stdexcept>

// Include the Hyperscan header
#include <hs/hs.h>

// Structure to hold regex patterns using C++ containers
struct RegexPatterns {
    std::vector<std::string> expressions;
    std::vector<unsigned int> ids;
    std::vector<unsigned int> flags;
};

// Structure to hold input data using C++ containers
struct InputData {
    std::vector<std::string> lines;
    size_t total_bytes = 0;
};

// Match results for a single line is a vector of matched IDs
using MatchResult = std::vector<unsigned int>;

// Match handler callback for Hyperscan (must be a C-style function)
static int event_handler(unsigned int id, [[maybe_unused]] unsigned long long from,
                         [[maybe_unused]] unsigned long long to, [[maybe_unused]] unsigned int flags, void *ctx) {
    MatchResult* matches = static_cast<MatchResult*>(ctx);
    // To avoid duplicates from a single pattern matching multiple times, check if it's already there
    if (std::find(matches->begin(), matches->end(), id) == matches->end()) {
        matches->push_back(id);
    }
    return 0; // Continue scanning
}

// Loads regex patterns from a file into the RegexPatterns struct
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
            patterns.flags.push_back(HS_FLAG_MULTILINE | HS_FLAG_DOTALL);
        }
    }
    std::cout << "Loaded " << patterns.expressions.size() << " patterns from " << filename << std::endl;
    return true;
}

// Loads input data from a file into the InputData struct
bool load_input_data(const std::string& filename, InputData& data) {
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening input file: " << filename << std::endl;
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        // Hyperscan works better if the newline is kept, but we can also remove it.
        // For consistency with original code, we'll keep the full line as read.
        data.lines.push_back(line);
        data.total_bytes += line.length();
    }
    
    double mb = data.total_bytes / (1024.0 * 1024.0);
    std::cout << "Loaded " << data.lines.size() << " lines (" << std::fixed << std::setprecision(2) << mb << " MB) from " << filename << std::endl;
    return true;
}

// Worker function for each thread
void scan_worker(
    const hs_database_t* database,
    const InputData& input_data,
    std::vector<MatchResult>& all_results,
    size_t start_idx,
    size_t end_idx,
    std::atomic<size_t>& total_matches) 
{
    hs_scratch_t *scratch = nullptr;
    if (hs_alloc_scratch(database, &scratch) != HS_SUCCESS) {
        std::cerr << "Error allocating scratch space." << std::endl;
        return;
    }

    size_t matches_in_thread = 0;
    for (size_t i = start_idx; i < end_idx; ++i) {
        if (hs_scan(database, 
                    input_data.lines[i].c_str(), 
                    input_data.lines[i].length(), 
                    0, 
                    scratch, 
                    event_handler, 
                    &all_results[i]) != HS_SUCCESS) {
            // Error handling can be added here if needed
        }
        matches_in_thread += all_results[i].size();
    }
    
    total_matches += matches_in_thread;
    hs_free_scratch(scratch);
}


// Writes the final match results to a file
void write_match_results(const std::string& output_file, std::vector<MatchResult>& results) {
    std::ofstream file(output_file);
    if (!file.is_open()) {
        std::cerr << "Error opening output file: " << output_file << std::endl;
        return;
    }

    for (auto& line_matches : results) {
        if (!line_matches.empty()) {
            // Use std::sort for efficient sorting
            std::sort(line_matches.begin(), line_matches.end());
            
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

// Writes the performance metrics for a single run to a correctly named CSV file
void write_performance_csv(
    const std::string& dataset_name,
    int num_threads,
    double total_time_sec,
    size_t total_lines,
    size_t total_bytes,
    size_t total_matches)
{
    // Construct the filename as per assignment specification
    std::string student_id = "400104801";
    std::string csv_filename = "Results_HW3_MCC_030402_" + student_id + 
                               "_CPU_" + dataset_name + "_" + 
                               std::to_string(num_threads) + ".csv";

    std::ofstream file(csv_filename);
    if (!file.is_open()) {
        std::cerr << "Error opening CSV file: " << csv_filename << std::endl;
        return;
    }

    // Calculate metrics
    double throughput_input_per_sec = total_lines / total_time_sec;
    double throughput_mbytes_per_sec = (total_bytes / (1024.0 * 1024.0)) / total_time_sec;
    double throughput_match_per_sec = total_matches / total_time_sec;
    double latency_ms = (total_time_sec * 1000.0) / total_lines;

    // Write header and data row
    file << "threads,throughput_input_per_sec,throughput_mbytes_per_sec,throughput_match_per_sec,latency\n";
    file << std::fixed << std::setprecision(2)
         << num_threads << ","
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

    // 1. Load patterns
    RegexPatterns patterns;
    if (!load_patterns(patterns_file, patterns)) {
        return 1;
    }

    // 2. Compile patterns with Hyperscan
    hs_database_t* database = nullptr;
    hs_compile_error_t* compile_err = nullptr;
    std::vector<const char*> expressions_cstr;
    for(const auto& expr : patterns.expressions) {
        expressions_cstr.push_back(expr.c_str());
    }

    std::cout << "Compiling " << patterns.expressions.size() << " patterns with Hyperscan..." << std::endl;
    if (hs_compile_multi(expressions_cstr.data(),
                        patterns.flags.data(),
                        patterns.ids.data(),
                        patterns.expressions.size(),
                        HS_MODE_BLOCK,
                        nullptr,
                        &database,
                        &compile_err) != HS_SUCCESS) {
        std::cerr << "Error compiling patterns: " << compile_err->message << std::endl;
        hs_free_compile_error(compile_err);
        return 1;
    }
    std::cout << "Patterns compiled successfully." << std::endl;

    // 3. Load input data
    InputData input_data;
    if (!load_input_data(input_file, input_data)) {
        hs_free_database(database);
        return 1;
    }

    // 4. Run tests with different thread counts
    std::vector<int> thread_counts = {1, 2, 4, 8, 16, 32};
    std::string dataset_name = get_dataset_name(input_file);

    for (size_t i = 0; i < thread_counts.size(); ++i) {
        int num_threads = thread_counts[i];
        std::cout << "\n=== Testing with " << num_threads << " thread(s) ===" << std::endl;
        
        std::vector<MatchResult> all_results(input_data.lines.size());
        std::atomic<size_t> total_matches{0};
        std::vector<std::thread> threads;

        auto start_time = std::chrono::high_resolution_clock::now();

        // Partition data and create threads
        size_t lines_per_thread = input_data.lines.size() / num_threads;
        size_t start_idx = 0;
        for (int t = 0; t < num_threads; ++t) {
            size_t end_idx = (t == num_threads - 1) ? input_data.lines.size() : start_idx + lines_per_thread;
            threads.emplace_back(scan_worker, database, std::ref(input_data), std::ref(all_results), start_idx, end_idx, std::ref(total_matches));
            start_idx = end_idx;
        }

        // Wait for all threads to complete
        for (auto& t : threads) {
            t.join();
        }

        auto end_time = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double> total_duration = end_time - start_time;

        std::cout << "Threads: " << num_threads 
                  << ", Time: " << std::fixed << std::setprecision(3) << total_duration.count() << " sec"
                  << ", Matches: " << total_matches << std::endl;

        // Write performance CSV for this specific run
        write_performance_csv(dataset_name, num_threads, total_duration.count(), input_data.lines.size(), input_data.total_bytes, total_matches);

        // Write full match results file only on the first run
        if (i == 0) {
            std::string output_match_file = "matches_" + dataset_name + ".txt";
            write_match_results(output_match_file, all_results);
        }
    }

    // Cleanup
    hs_free_database(database);

    std::cout << "\nProcessing complete!" << std::endl;
    return 0;
}