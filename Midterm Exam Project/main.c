#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdbool.h>
#include <time.h>
#include <sys/stat.h>  // Added for mkdir

/**
 * References:
 * [1] Herlihy, M., & Shavit, N. (2012). The Art of Multiprocessor Programming.
 *     Morgan Kaufmann. - For fine-grained locking approach
 * [2] Cormen, T. H., Leiserson, C. E., Rivest, R. L., & Stein, C. (2009).
 *     Introduction to Algorithms (3rd ed.). MIT Press. - For hash table implementation
 * [3] McKenney, P. E. (2010). Memory Barriers: a Hardware View for Software Hackers.
 *     Linux Technology Center, IBM Beaverton. - For thread synchronization principles
 */

typedef struct {
    char *ptr;
    size_t length;
} StringMetadata;

typedef struct {
    size_t data_size;
    int threads;
    size_t tsize;
    const char *filename;
} ProgramArgs;

size_t parse_size(const char *str) {
    size_t len = strlen(str);
    size_t multiplier = 1;

    if (str[len - 1] == 'K' || str[len - 1] == 'k') {
        multiplier = 1000;
        len--;
    } else if (str[len - 1] == 'M' || str[len - 1] == 'm') {
        multiplier = 1000000;
        len--;
    }

    char num[32];
    strncpy(num, str, len);
    num[len] = '\0';

    return strtoull(num, NULL, 10) * multiplier;
}

int parse_arguments(int argc, char *argv[], ProgramArgs *args) {
    if (argc != 9) {
        fprintf(stderr, "Usage: %s --data_size <size> --threads <num> --tsize <size> --input <file>\n", argv[0]);
        return 1;
    }

    for (int i = 1; i < argc; i += 2) {
        if (strcmp(argv[i], "--data_size") == 0) {
            args->data_size = parse_size(argv[i + 1]);
        } else if (strcmp(argv[i], "--threads") == 0) {
            args->threads = atoi(argv[i + 1]);
        } else if (strcmp(argv[i], "--tsize") == 0) {
            args->tsize = parse_size(argv[i + 1]);
        } else if (strcmp(argv[i], "--input") == 0) {
            args->filename = argv[i + 1];
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            return 1;
        }
    }

    return 0;
}

int preprocess(const char *filename, size_t *lineCount, size_t *totalDataSize) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("Error opening file");
        return 1;
    }

    char line[1024];
    *lineCount = 0;
    *totalDataSize = 0;

    while (fgets(line, sizeof(line), file)) {
        (*lineCount)++;
        *totalDataSize += strlen(line);
    }

    fclose(file);
    return 0;
}

int allocate_memory(size_t lineCount, size_t totalDataSize, StringMetadata **metadata, char **data) {
    *metadata = (StringMetadata *)malloc(lineCount * sizeof(StringMetadata));
    if (!*metadata) {
        perror("Memory allocation failed for metadata");
        return 1;
    }

    *data = (char *)malloc(totalDataSize + 1);
    if (!*data) {
        perror("Memory allocation failed for data");
        free(*metadata);
        return 1;
    }

    return 0;
}

int read_data(const char *filename, size_t lineCount, StringMetadata *metadata, char *data) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        perror("Error opening file");
        return 1;
    }

    char line[1024];
    size_t totalDataAllocated = 0;
    size_t totalStrings = 0;

    while (fgets(line, sizeof(line), file) && totalStrings < lineCount) {
        size_t len = strlen(line);
        if (line[len - 1] == '\n') {
            line[len - 1] = '\0';
            len--;
        }

        memcpy(data + totalDataAllocated, line, len);
        data[totalDataAllocated + len] = '\0';

        metadata[totalStrings].ptr = data + totalDataAllocated;
        metadata[totalStrings].length = len;

        totalDataAllocated += len + 1;
        totalStrings++;
    }

    fclose(file);
    return 0;
}

// Thread-related structures for our implementation
typedef struct {
    size_t start_idx;
    size_t end_idx;
    StringMetadata *metadata;
    size_t *indices;
    int *hashTable;
    pthread_mutex_t *tableLocks;
    size_t tableSize;
    int *collisionCount;
    pthread_mutex_t *collisionMutex;
} ThreadArgs;

/**
 * Function to compute a hash for a string (djb2 algorithm)
 * This algorithm has good distribution properties for string data
 * Source: https://www.cse.yorku.ca/~oz/hash.html
 */
unsigned long hash_string(const char *str, size_t len) {
    unsigned long hash = 5381;
    for (size_t i = 0; i < len; i++) {
        hash = ((hash << 5) + hash) + str[i]; // hash * 33 + c
    }
    return hash;
}

/**
 * Function to compare two strings
 * Returns true if strings are equal, false otherwise
 */
bool strings_equal(const char *str1, size_t len1, const char *str2, size_t len2) {
    if (len1 != len2) {
        return false;
    }
    return memcmp(str1, str2, len1) == 0;
}

/**
 * Find or insert a string in the hash table
 * Uses linear probing for collision resolution
 * Returns the index in the hash table
 */
size_t find_or_insert(StringMetadata *meta, StringMetadata *allMetadata, int *hashTable,
                      pthread_mutex_t *tableLocks, size_t tableSize,
                      int *collisionCount, pthread_mutex_t *collisionMutex) {
    const char *str = meta->ptr;
    size_t len = meta->length;

    // Compute the hash
    unsigned long hash_val = hash_string(str, len);
    size_t index = hash_val % tableSize;

    // Collision resolution using linear probing
    size_t original_index = index;
    bool collision_occurred = false;

    while (true) {
        pthread_mutex_lock(&tableLocks[index]);

        // If empty slot, insert here
        if (hashTable[index] == -1) {
            // We found an empty slot, insert the index of the string
            hashTable[index] = meta - allMetadata;  // Store the index of this string in metadata array

            if (collision_occurred) {
                pthread_mutex_lock(collisionMutex);
                (*collisionCount)++;
                pthread_mutex_unlock(collisionMutex);
            }

            pthread_mutex_unlock(&tableLocks[index]);
            return index;
        }

        // Check if this is the same string (already exists)
        StringMetadata *existing_meta = &allMetadata[hashTable[index]];
        if (strings_equal(existing_meta->ptr, existing_meta->length, str, len)) {
            pthread_mutex_unlock(&tableLocks[index]);
            return index;
        }

        // This is a collision, move to the next slot
        pthread_mutex_unlock(&tableLocks[index]);
        collision_occurred = true;

        // Move to next slot (linear probing)
        index = (index + 1) % tableSize;

        // If we've wrapped around, the table is full (should not happen with our sizing)
        if (index == original_index) {
            fprintf(stderr, "Hash table is full! Increase table size.\n");
            exit(1);
        }
    }
}

/**
 * Thread function for processing strings
 */
void* process_strings(void *arg) {
    ThreadArgs *args = (ThreadArgs *)arg;

    for (size_t i = args->start_idx; i < args->end_idx; i++) {
        args->indices[i] = find_or_insert(&args->metadata[i], args->metadata,
                                          args->hashTable, args->tableLocks,
                                          args->tableSize, args->collisionCount,
                                          args->collisionMutex);
    }

    return NULL;
}

/**
 * Function to verify that index pattern matches data pattern
 */
bool verify_index_pattern(StringMetadata *metadata, size_t *indices, size_t lineCount, size_t tableSize) {
    // Create a mapping from string content to its first occurrence index
    size_t *first_occurrence = (size_t *)malloc(lineCount * sizeof(size_t));
    if (!first_occurrence) {
        perror("Memory allocation failed for pattern verification");
        return false;
    }

    // Initialize with "not found" marker
    for (size_t i = 0; i < lineCount; i++) {
        first_occurrence[i] = lineCount; // Invalid index as marker
    }

    // Map for string to first index occurrence
    bool result = true;

    // First pass: record first occurrence of each string
    for (size_t i = 0; i < lineCount; i++) {
        // Find if this string occurred before
        bool found = false;
        for (size_t j = 0; j < i; j++) {
            if (metadata[j].length == metadata[i].length &&
                memcmp(metadata[j].ptr, metadata[i].ptr, metadata[i].length) == 0) {
                first_occurrence[i] = j;
                found = true;
                break;
            }
        }

        if (!found) {
            first_occurrence[i] = i; // This is the first occurrence
        }
    }

    // Second pass: verify that indices match the pattern
    for (size_t i = 0; i < lineCount; i++) {
        for (size_t j = i + 1; j < lineCount; j++) {
            // If strings are equal
            if (metadata[i].length == metadata[j].length &&
                memcmp(metadata[i].ptr, metadata[j].ptr, metadata[i].length) == 0) {
                // Their indices must be equal
                if (indices[i] != indices[j]) {
                    printf("Pattern mismatch: Strings at positions %zu and %zu are equal but have different indices\n",
                           i, j);
                    result = false;
                }
            }
                // If strings are different
            else if (metadata[i].length != metadata[j].length ||
                     memcmp(metadata[i].ptr, metadata[j].ptr, metadata[i].length) != 0) {
                // Their indices must be different
                if (indices[i] == indices[j]) {
                    printf("Pattern mismatch: Strings at positions %zu and %zu are different but have the same index\n",
                           i, j);
                    result = false;
                }
            }
        }
    }

    // Verify unique count
    size_t unique_indices = 0;
    bool *seen = (bool *)calloc(tableSize, sizeof(bool));
    if (!seen) {
        perror("Memory allocation failed for uniqueness verification");
        free(first_occurrence);
        return false;
    }

    for (size_t i = 0; i < lineCount; i++) {
        if (!seen[indices[i]]) {
            seen[indices[i]] = true;
            unique_indices++;
        }
    }

    // Check if unique index count matches the expected unique data count (1/5 of total data)
    if (unique_indices != lineCount / 5) {
        printf("Pattern mismatch: Expected %zu unique indices, found %zu\n",
               lineCount / 5, unique_indices);
        result = false;
    }

    free(first_occurrence);
    free(seen);
    return result;
}

/**
 * Function to save indices to a result file
 */
void save_indices_to_file(const char *filename, size_t *indices, size_t lineCount) {
    FILE *file = fopen(filename, "w");
    if (!file) {
        perror("Error opening result file");
        return;
    }

    // Write indices as comma-separated values
    for (size_t i = 0; i < lineCount; i++) {
        fprintf(file, "%zu", indices[i]);
        if (i < lineCount - 1) {
            fprintf(file, ",");
        }
    }

    fclose(file);
}

/**
 * Function to save performance results
 */
void save_performance_results(const char *filename, double execution_time, int collisionCount) {
    FILE *file = fopen(filename, "w");
    if (!file) {
        perror("Error opening performance results file");
        return;
    }

    fprintf(file, "ExecutionTime: %.2f ms\n", execution_time);
    fprintf(file, "NumberOfHandledCollision: %d\n", collisionCount);

    fclose(file);
}

int run_app(const ProgramArgs *args) {
    size_t lineCount = 0, totalDataSize = 0;
    if (preprocess(args->filename, &lineCount, &totalDataSize) != 0) return 1;

    if (lineCount == 0) {
        printf("The file is empty.\n");
        return 1;
    }

    StringMetadata *metadata = NULL;
    char *data = NULL;

    if (allocate_memory(lineCount, totalDataSize, &metadata, &data) != 0) return 1;

    if (read_data(args->filename, lineCount, metadata, data) != 0) {
        free(metadata);
        free(data);
        return 1;
    }

    ////////////////////////////////////////Write Your Code//////////////////////////////////////////////

    // Calculate unique count (1/5 of total as per problem statement)
    size_t uniqueCount = lineCount / 5;

    // Allocate memory for indices
    size_t *indices = (size_t *)malloc(lineCount * sizeof(size_t));
    if (!indices) {
        perror("Memory allocation failed for indices");
        free(metadata);
        free(data);
        return 1;
    }

    // Initialize hash table with table size from args
    size_t tableSize = args->tsize;
    int *hashTable = (int *)malloc(tableSize * sizeof(int));
    if (!hashTable) {
        perror("Memory allocation failed for hash table");
        free(metadata);
        free(data);
        free(indices);
        return 1;
    }

    // Initialize hash table with -1 (empty)
    for (size_t i = 0; i < tableSize; i++) {
        hashTable[i] = -1;
    }

    // Initialize table locks for thread safety
    pthread_mutex_t *tableLocks = (pthread_mutex_t *)malloc(tableSize * sizeof(pthread_mutex_t));
    if (!tableLocks) {
        perror("Memory allocation failed for table locks");
        free(metadata);
        free(data);
        free(indices);
        free(hashTable);
        return 1;
    }

    for (size_t i = 0; i < tableSize; i++) {
        pthread_mutex_init(&tableLocks[i], NULL);
    }

    // Initialize collision counter and mutex
    int collisionCount = 0;
    pthread_mutex_t collisionMutex = PTHREAD_MUTEX_INITIALIZER;

    // Start timing
    clock_t start_time = clock();

    // Process strings based on number of threads
    int numThreads = args->threads;

    if (numThreads <= 1) {
        // Single-threaded processing
        ThreadArgs targs;
        targs.start_idx = 0;
        targs.end_idx = lineCount;
        targs.metadata = metadata;
        targs.indices = indices;
        targs.hashTable = hashTable;
        targs.tableLocks = tableLocks;
        targs.tableSize = tableSize;
        targs.collisionCount = &collisionCount;
        targs.collisionMutex = &collisionMutex;

        process_strings(&targs);
    } else {
        // Multi-threaded processing
        pthread_t *threads = (pthread_t *)malloc(numThreads * sizeof(pthread_t));
        if (!threads) {
            perror("Memory allocation failed for threads");
            free(metadata);
            free(data);
            free(indices);
            free(hashTable);
            free(tableLocks);
            return 1;
        }

        ThreadArgs *threadArgs = (ThreadArgs *)malloc(numThreads * sizeof(ThreadArgs));
        if (!threadArgs) {
            perror("Memory allocation failed for thread arguments");
            free(metadata);
            free(data);
            free(indices);
            free(hashTable);
            free(tableLocks);
            free(threads);
            return 1;
        }

        size_t chunk_size = lineCount / numThreads;
        size_t remaining = lineCount % numThreads;
        size_t current_idx = 0;

        // Create threads
        for (int i = 0; i < numThreads; i++) {
            threadArgs[i].start_idx = current_idx;
            threadArgs[i].end_idx = current_idx + chunk_size + (i < remaining ? 1 : 0);
            threadArgs[i].metadata = metadata;
            threadArgs[i].indices = indices;
            threadArgs[i].hashTable = hashTable;
            threadArgs[i].tableLocks = tableLocks;
            threadArgs[i].tableSize = tableSize;
            threadArgs[i].collisionCount = &collisionCount;
            threadArgs[i].collisionMutex = &collisionMutex;

            current_idx = threadArgs[i].end_idx;

            pthread_create(&threads[i], NULL, process_strings, &threadArgs[i]);
        }

        // Join threads
        for (int i = 0; i < numThreads; i++) {
            pthread_join(threads[i], NULL);
        }

        free(threads);
        free(threadArgs);
    }

    // End timing
    clock_t end_time = clock();
    double execution_time = ((double)(end_time - start_time) / CLOCKS_PER_SEC) * 1000.0; // Convert to ms

    // Create the results directory if it doesn't exist
#ifdef _WIN32
    mkdir("results");  // Windows
#else
    mkdir("results", 0777);  // Linux/Unix/macOS
#endif

    // Save indices to a file
    char index_filename[128];
    sprintf(index_filename, "results/indices_%zuK_%d_%zuK.txt",
            args->data_size / 1000, numThreads, tableSize / 1000);
    save_indices_to_file(index_filename, indices, lineCount);

    // Save performance results
    char result_filename[128];
    sprintf(result_filename, "results/Results_MCC_030402_400104801_%zuK_%d_%zuK.txt",
            args->data_size / 1000, numThreads, tableSize / 1000);
    save_performance_results(result_filename, execution_time, collisionCount);

    // Print results
    printf("Execution time: %.2f ms\n", execution_time);
    printf("Number of collisions handled: %d\n", collisionCount);

    // Verify that index pattern matches data pattern
    // bool pattern_valid = verify_index_pattern(metadata, indices, lineCount, tableSize);
    // if (!pattern_valid) {
        // fprintf(stderr, "WARNING: Index pattern does not correctly match data pattern!\n");
    // } else {
        // printf("Index pattern verification: PASSED\n");
    // }

    // Clean up
    for (size_t i = 0; i < tableSize; i++) {
        pthread_mutex_destroy(&tableLocks[i]);
    }
    pthread_mutex_destroy(&collisionMutex);

    free(tableLocks);
    free(hashTable);
    free(indices);

    /////////////////////////////////////////////////////////////////////////////////////////////////////

    free(metadata);
    free(data);
    return 0;
}

int main(int argc, char *argv[]) {
    ProgramArgs args;
    if (parse_arguments(argc, argv, &args) != 0) {
        return 1;
    }

    return run_app(&args);
}