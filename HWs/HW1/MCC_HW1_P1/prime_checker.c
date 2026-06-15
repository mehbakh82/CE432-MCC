// prime_checker.c
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <math.h>
#include <time.h>
#include <stdbool.h>
#include <string.h>

// Structure to pass data to threads
typedef struct {
    long long number;
    long long start;
    long long end;
    int divisor_count;
    bool has_divisor;
    int thread_id;
} ThreadData;

// Global variables for thread synchronization
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
int total_divisors = 0;
bool is_prime_global = true;

// Function to check divisors in a range (for multi-threaded version)
void* check_divisors_range(void* arg) {
    ThreadData* data = (ThreadData*)arg;
    int local_divisor_count = 0;
    bool found_divisor = false;
    
    for (long long i = data->start; i <= data->end; i++) {
        if (data->number % i == 0) {
            local_divisor_count++;
            if (i > 1 && i < data->number) {
                found_divisor = true;
            }
        }
    }
    
    // Update global results with mutex
    pthread_mutex_lock(&mutex);
    total_divisors += local_divisor_count;
    if (found_divisor) {
        is_prime_global = false;
    }
    pthread_mutex_unlock(&mutex);
    
    data->divisor_count = local_divisor_count;
    data->has_divisor = found_divisor;
    
    return NULL;
}

// Single-threaded prime checker
bool check_prime_single_threaded(long long n, int* divisor_count) {
    *divisor_count = 0;
    
    if (n <= 1) return false;
    if (n == 2) {
        *divisor_count = 2; // 1 and 2
        return true;
    }
    if (n % 2 == 0) {
        // Count all divisors for even numbers
        for (long long i = 1; i <= n; i++) {
            if (n % i == 0) {
                (*divisor_count)++;
            }
        }
        return false;
    }
    
    // For odd numbers, check up to sqrt(n) for primality
    // but count all divisors
    bool is_prime = true;
    long long sqrt_n = (long long)sqrt(n);
    
    // Count divisors
    *divisor_count = 2; // 1 and n are always divisors
    
    for (long long i = 2; i <= sqrt_n; i++) {
        if (n % i == 0) {
            is_prime = false;
            (*divisor_count)++;
            if (i != n/i) {
                (*divisor_count)++; // Count the paired divisor
            }
        }
    }
    
    // If we need to count all divisors (not just up to sqrt)
    // This is more accurate but slower for large numbers
    *divisor_count = 0;
    for (long long i = 1; i <= n; i++) {
        if (n % i == 0) {
            (*divisor_count)++;
        }
    }
    
    return is_prime;
}

// Multi-threaded prime checker
bool check_prime_multi_threaded(long long n, int num_threads, int* divisor_count) {
    if (n <= 1) return false;
    if (n == 2) {
        *divisor_count = 2;
        return true;
    }
    
    // Reset global variables
    total_divisors = 0;
    is_prime_global = true;
    
    pthread_t* threads = malloc(num_threads * sizeof(pthread_t));
    ThreadData* thread_data = malloc(num_threads * sizeof(ThreadData));
    
    // Divide the work among threads
    long long range_size = n / num_threads;
    long long remainder = n % num_threads;
    
    long long current_start = 1;
    
    // Create threads
    for (int i = 0; i < num_threads; i++) {
        thread_data[i].number = n;
        thread_data[i].start = current_start;
        thread_data[i].end = current_start + range_size - 1;
        
        // Add remainder to last thread
        if (i == num_threads - 1) {
            thread_data[i].end += remainder;
        }
        
        thread_data[i].divisor_count = 0;
        thread_data[i].has_divisor = false;
        thread_data[i].thread_id = i;
        
        pthread_create(&threads[i], NULL, check_divisors_range, &thread_data[i]);
        
        current_start = thread_data[i].end + 1;
    }
    
    // Wait for all threads to complete
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }
    
    *divisor_count = total_divisors;
    
    free(threads);
    free(thread_data);
    
    return is_prime_global && (total_divisors == 2);
}

// Function to get current time in microseconds
double get_time() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1000000000.0;
}

// Function to test a number with different thread counts
void test_number(long long number, FILE* output_file) {
    int divisor_count;
    double start_time, end_time, elapsed_time;
    
    printf("\n========================================\n");
    printf("Testing number: %lld\n", number);
    printf("========================================\n");
    
    fprintf(output_file, "\nNumber: %lld\n", number);
    fprintf(output_file, "----------------------------------------\n");
    
    // Single-threaded test
    printf("\nSingle-threaded execution:\n");
    start_time = get_time();
    bool is_prime_single = check_prime_single_threaded(number, &divisor_count);
    end_time = get_time();
    elapsed_time = end_time - start_time;
    
    printf("  Is Prime: %s\n", is_prime_single ? "Yes" : "No");
    printf("  Divisor Count: %d\n", divisor_count);
    printf("  Execution Time: %.6f seconds\n", elapsed_time);
    
    fprintf(output_file, "Single-threaded:\n");
    fprintf(output_file, "  Is Prime: %s\n", is_prime_single ? "Yes" : "No");
    fprintf(output_file, "  Divisor Count: %d\n", divisor_count);
    fprintf(output_file, "  Time: %.6f seconds\n", elapsed_time);
    
    double single_thread_time = elapsed_time;
    
    // Multi-threaded tests
    int thread_counts[] = {2, 4, 8, 16, 32, 64};
    int num_tests = sizeof(thread_counts) / sizeof(thread_counts[0]);
    
    fprintf(output_file, "\nMulti-threaded Results:\n");
    fprintf(output_file, "Threads | Time (sec) | Speedup | Efficiency\n");
    fprintf(output_file, "--------|------------|---------|------------\n");
    
    for (int i = 0; i < num_tests; i++) {
        int num_threads = thread_counts[i];
        
        printf("\nMulti-threaded with %d threads:\n", num_threads);
        
        start_time = get_time();
        bool is_prime_multi = check_prime_multi_threaded(number, num_threads, &divisor_count);
        end_time = get_time();
        elapsed_time = end_time - start_time;
        
        double speedup = single_thread_time / elapsed_time;
        double efficiency = speedup / num_threads * 100;
        
        printf("  Is Prime: %s\n", is_prime_multi ? "Yes" : "No");
        printf("  Divisor Count: %d\n", divisor_count);
        printf("  Execution Time: %.6f seconds\n", elapsed_time);
        printf("  Speedup: %.2fx\n", speedup);
        printf("  Efficiency: %.1f%%\n", efficiency);
        
        fprintf(output_file, "%7d | %10.6f | %7.2fx | %9.1f%%\n", 
                num_threads, elapsed_time, speedup, efficiency);
    }
}

int main(int argc, char* argv[]) {
    FILE* output_file = fopen("prime_results.txt", "w");
    if (!output_file) {
        printf("Error: Could not create output file\n");
        return 1;
    }
    
    fprintf(output_file, "Prime Number Checker - Performance Analysis\n");
    fprintf(output_file, "==========================================\n");
    
    // Test different types of numbers
    long long test_numbers[] = {
        97,           // Small prime
        100,          // Small composite
        1009,         // Medium prime
        10000,        // Medium composite
        100003,       // Large prime
        1000000,      // Large composite
        10000019,     // Very large prime
        100000000,    // Very large composite
        1000000007    // Huge prime (commonly used in programming)
    };
    
    int num_tests = sizeof(test_numbers) / sizeof(test_numbers[0]);
    
    // If command line argument provided, use it
    if (argc > 1) {
        long long custom_number = atoll(argv[1]);
        test_number(custom_number, output_file);
    } else {
        // Run predefined tests
        for (int i = 0; i < num_tests; i++) {
            test_number(test_numbers[i], output_file);
        }
    }
    
    fclose(output_file);
    
    printf("\n========================================\n");
    printf("Results saved to prime_results.txt\n");
    printf("========================================\n");
    
    return 0;
}