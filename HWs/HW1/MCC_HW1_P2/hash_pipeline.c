
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <openssl/sha.h>
#include <openssl/md5.h>
#include <time.h>
#include <unistd.h>
#include <sys/time.h>

#define MAX_INPUT_SIZE 1024
#define MAX_THREADS 64

// Structure for passing data between pipeline stages
typedef struct {
    unsigned char *data;
    int data_len;
    int ready;
    pthread_mutex_t mutex;
    pthread_cond_t cond;
} PipelineBuffer;

// Structure for thread arguments
typedef struct {
    int thread_id;
    int total_threads;
    int iterations;
    PipelineBuffer *input_buffer;
    PipelineBuffer *output_buffer;
    FILE *output_file;
    int is_last;
} ThreadArgs;

// Global variables for timing
struct timeval start_time, end_time;

// Function to apply SHA1 hash N times
void apply_sha1_n_times(unsigned char *data, int *data_len, int n) {
    unsigned char temp[SHA_DIGEST_LENGTH];
    
    for (int i = 0; i < n; i++) {
        SHA1(data, *data_len, temp);
        memcpy(data, temp, SHA_DIGEST_LENGTH);
        *data_len = SHA_DIGEST_LENGTH;
    }
}

// Function to apply MD5 hash N times
void apply_md5_n_times(unsigned char *data, int *data_len, int n) {
    unsigned char temp[MD5_DIGEST_LENGTH];
    
    for (int i = 0; i < n; i++) {
        MD5(data, *data_len, temp);
        memcpy(data, temp, MD5_DIGEST_LENGTH);
        *data_len = MD5_DIGEST_LENGTH;
    }
}

// Pipeline thread function
void* pipeline_thread(void *arg) {
    ThreadArgs *args = (ThreadArgs*)arg;
    unsigned char local_data[MAX_INPUT_SIZE];
    int local_data_len;
    
    while (1) {
        // Wait for input data
        pthread_mutex_lock(&args->input_buffer->mutex);
        while (!args->input_buffer->ready) {
            pthread_cond_wait(&args->input_buffer->cond, &args->input_buffer->mutex);
        }
        
        // Check for termination signal (data_len = -1)
        if (args->input_buffer->data_len == -1) {
            args->input_buffer->ready = 0;
            pthread_mutex_unlock(&args->input_buffer->mutex);
            
            // Pass termination signal to next thread
            if (!args->is_last) {
                pthread_mutex_lock(&args->output_buffer->mutex);
                args->output_buffer->data_len = -1;
                args->output_buffer->ready = 1;
                pthread_cond_signal(&args->output_buffer->cond);
                pthread_mutex_unlock(&args->output_buffer->mutex);
            }
            break;
        }
        
        // Copy input data
        memcpy(local_data, args->input_buffer->data, args->input_buffer->data_len);
        local_data_len = args->input_buffer->data_len;
        args->input_buffer->ready = 0;
        pthread_cond_signal(&args->input_buffer->cond);
        pthread_mutex_unlock(&args->input_buffer->mutex);
        
        // Apply hash function based on thread ID (odd=SHA1, even=MD5)
        if (args->thread_id % 2 == 1) {
            apply_sha1_n_times(local_data, &local_data_len, args->iterations);
        } else {
            apply_md5_n_times(local_data, &local_data_len, args->iterations);
        }
        
        // Pass data to next thread or write to output
        if (args->is_last) {
            // Write to output file
            fprintf(args->output_file, "Output %d: ", args->thread_id);
            for (int i = 0; i < local_data_len; i++) {
                fprintf(args->output_file, "%02x", local_data[i]);
            }
            fprintf(args->output_file, "\n");
        } else {
            // Pass to next thread
            pthread_mutex_lock(&args->output_buffer->mutex);
            while (args->output_buffer->ready) {
                pthread_cond_wait(&args->output_buffer->cond, &args->output_buffer->mutex);
            }
            memcpy(args->output_buffer->data, local_data, local_data_len);
            args->output_buffer->data_len = local_data_len;
            args->output_buffer->ready = 1;
            pthread_cond_signal(&args->output_buffer->cond);
            pthread_mutex_unlock(&args->output_buffer->mutex);
        }
    }
    
    return NULL;
}

// Multi-threaded pipeline implementation
void multi_threaded_hash(FILE *input_file, FILE *output_file, int num_threads, int iterations) {
    pthread_t threads[MAX_THREADS];
    ThreadArgs thread_args[MAX_THREADS];
    PipelineBuffer buffers[MAX_THREADS + 1];
    char line[MAX_INPUT_SIZE];
    
    // Initialize buffers
    for (int i = 0; i <= num_threads; i++) {
        buffers[i].data = (unsigned char*)malloc(MAX_INPUT_SIZE);
        buffers[i].ready = 0;
        pthread_mutex_init(&buffers[i].mutex, NULL);
        pthread_cond_init(&buffers[i].cond, NULL);
    }
    
    // Create threads
    for (int i = 0; i < num_threads; i++) {
        thread_args[i].thread_id = i + 1;
        thread_args[i].total_threads = num_threads;
        thread_args[i].iterations = iterations;
        thread_args[i].input_buffer = &buffers[i];
        thread_args[i].output_buffer = &buffers[i + 1];
        thread_args[i].output_file = output_file;
        thread_args[i].is_last = (i == num_threads - 1);
        
        pthread_create(&threads[i], NULL, pipeline_thread, &thread_args[i]);
    }
    
    // Process input file
    while (fgets(line, sizeof(line), input_file)) {
        // Remove newline
        line[strcspn(line, "\n")] = 0;
        int len = strlen(line);
        
        // Send to first thread
        pthread_mutex_lock(&buffers[0].mutex);
        while (buffers[0].ready) {
            pthread_cond_wait(&buffers[0].cond, &buffers[0].mutex);
        }
        memcpy(buffers[0].data, line, len);
        buffers[0].data_len = len;
        buffers[0].ready = 1;
        pthread_cond_signal(&buffers[0].cond);
        pthread_mutex_unlock(&buffers[0].mutex);
    }
    
    // Send termination signal
    pthread_mutex_lock(&buffers[0].mutex);
    while (buffers[0].ready) {
        pthread_cond_wait(&buffers[0].cond, &buffers[0].mutex);
    }
    buffers[0].data_len = -1;
    buffers[0].ready = 1;
    pthread_cond_signal(&buffers[0].cond);
    pthread_mutex_unlock(&buffers[0].mutex);
    
    // Wait for threads to finish
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }
    
    // Cleanup
    for (int i = 0; i <= num_threads; i++) {
        free(buffers[i].data);
        pthread_mutex_destroy(&buffers[i].mutex);
        pthread_cond_destroy(&buffers[i].cond);
    }
}

// Single-threaded simulation
void single_threaded_hash(FILE *input_file, FILE *output_file, int num_threads, int iterations) {
    char line[MAX_INPUT_SIZE];
    unsigned char data[MAX_INPUT_SIZE];
    int data_len;
    
    while (fgets(line, sizeof(line), input_file)) {
        // Remove newline
        line[strcspn(line, "\n")] = 0;
        strcpy((char*)data, line);
        data_len = strlen(line);
        
        // Simulate pipeline: apply each thread's operation in sequence
        for (int i = 1; i <= num_threads; i++) {
            if (i % 2 == 1) {
                apply_sha1_n_times(data, &data_len, iterations);
            } else {
                apply_md5_n_times(data, &data_len, iterations);
            }
        }
        
        // Write output
        fprintf(output_file, "Output: ");
        for (int i = 0; i < data_len; i++) {
            fprintf(output_file, "%02x", data[i]);
        }
        fprintf(output_file, "\n");
    }
}

// Function to get current time in microseconds
long long get_time_microseconds() {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec * 1000000LL + tv.tv_usec;
}

int main(int argc, char *argv[]) {
    if (argc != 6) {
        printf("Usage: %s <input_file> <output_file> <num_threads> <iterations> <mode>\n", argv[0]);
        printf("mode: 0 for single-threaded, 1 for multi-threaded\n");
        return 1;
    }
    
    char *input_filename = argv[1];
    char *output_filename = argv[2];
    int num_threads = atoi(argv[3]);
    int iterations = atoi(argv[4]);
    int mode = atoi(argv[5]);
    
    FILE *input_file = fopen(input_filename, "r");
    if (!input_file) {
        perror("Error opening input file");
        return 1;
    }
    
    FILE *output_file = fopen(output_filename, "w");
    if (!output_file) {
        perror("Error opening output file");
        fclose(input_file);
        return 1;
    }
    
    long long start_time = get_time_microseconds();
    
    if (mode == 0) {
        printf("Running single-threaded simulation with %d stages, %d iterations each\n", 
               num_threads, iterations);
        single_threaded_hash(input_file, output_file, num_threads, iterations);
    } else {
        printf("Running multi-threaded pipeline with %d threads, %d iterations each\n", 
               num_threads, iterations);
        multi_threaded_hash(input_file, output_file, num_threads, iterations);
    }
    
    long long end_time = get_time_microseconds();
    double execution_time = (end_time - start_time) / 1000000.0;
    
    printf("Execution time: %.6f seconds\n", execution_time);
    
    // Write timing to a separate file for analysis
    FILE *timing_file = fopen("hash_timing.txt", "a");
    if (timing_file) {
        fprintf(timing_file, "%s,%d,%d,%ld,%.6f\n",
                mode == 0 ? "single" : "multi", num_threads, iterations, 
                ftell(input_file), execution_time);
        fclose(timing_file);
    }
    
    fclose(input_file);
    fclose(output_file);
    
    return 0;
}