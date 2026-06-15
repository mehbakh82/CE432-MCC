#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdbool.h>
#include <time.h>
#include <sys/stat.h>
#include <errno.h>

#define MAX_OPERATIONS 16

// --- Data Structures ---

typedef struct {
    char *action[MAX_OPERATIONS];
    char *input_files[MAX_OPERATIONS];
    int num_operations;
    size_t data_size;
    int threads;
    size_t tsize;
} ProgramArgs;

typedef struct {
    const char *ptr;
    size_t length;
} StringMetadata;

// A struct to hold entries in our hash table.
// This allows storing a reference to the actual string for correct comparisons.
typedef struct {
    const char *ptr;
    size_t length;
} HashTableEntry;

// A special marker for deleted entries (tombstone).
static char tombstone_char = 'T';
const char * const DELETED_MARKER = &tombstone_char;

// Thread arguments structure, now using HashTableEntry.
typedef struct {
    size_t start_idx;
    size_t end_idx;
    StringMetadata *metadata;
    const char *operation; // "insert" or "delete"
    HashTableEntry *hashTable;
    pthread_mutex_t *tableLocks;
    size_t tableSize;
    int *collisionCount;
    pthread_mutex_t *collisionMutex;
    char *results;       // Buffer to store results
    size_t *result_offset;
    pthread_mutex_t *resultMutex;
} ThreadArgs;


// --- Utility Functions ---

size_t parse_size(const char *str) {
    size_t len = strlen(str);
    size_t multiplier = 1;
    char num_str[32];

    if (len > 0 && (str[len - 1] == 'K' || str[len - 1] == 'k')) {
        multiplier = 1000;
        len--;
    } else if (len > 0 && (str[len - 1] == 'M' || str[len - 1] == 'm')) {
        multiplier = 1000000;
        len--;
    }

    strncpy(num_str, str, len);
    num_str[len] = '\0';

    return strtoull(num_str, NULL, 10) * multiplier;
}

// Function to compare two strings given their pointers and lengths.
bool strings_equal(const char *str1, size_t len1, const char *str2, size_t len2) {
    if (len1 != len2) {
        return false;
    }
    return memcmp(str1, str2, len1) == 0;
}

// Hash function (djb2 algorithm).
unsigned long hash_string(const char *str, size_t len) {
    unsigned long hash = 5381;
    for (size_t i = 0; i < len; i++) {
        hash = ((hash << 5) + hash) + (unsigned char)str[i];
    }
    return hash;
}


// --- Argument and File Handling ---

int parse_arguments(int argc, char *argv[], ProgramArgs *args) {
    args->num_operations = 0;
    int found_data_size = 0, found_threads = 0, found_tsize = 0;
    int found_flow = 0, found_input = 0;

    for (int i = 1; i < argc;) {
        if (strcmp(argv[i], "--data_size") == 0 && i + 1 < argc) {
            args->data_size = parse_size(argv[++i]);
            found_data_size = 1;
            i++;
        } else if (strcmp(argv[i], "--threads") == 0 && i + 1 < argc) {
            args->threads = atoi(argv[++i]);
            found_threads = 1;
            i++;
        } else if (strcmp(argv[i], "--tsize") == 0 && i + 1 < argc) {
            args->tsize = parse_size(argv[++i]);
            found_tsize = 1;
            i++;
        } else if (strcmp(argv[i], "--flow") == 0) {
            found_flow = 1;
            i++;
            while (i < argc && argv[i][0] != '-') {
                if (args->num_operations >= MAX_OPERATIONS) {
                    fprintf(stderr, "Error: Too many flow actions (max %d)\n", MAX_OPERATIONS);
                    return 1;
                }
                args->action[args->num_operations++] = argv[i++];
            }
            if (args->num_operations == 0) {
                fprintf(stderr, "Error: --flow must be followed by at least one action\n");
                return 1;
            }
        } else if (strcmp(argv[i], "--input") == 0) {
            found_input = 1;
            i++;
            int count = 0;
            while (i < argc && argv[i][0] != '-') {
                if (count >= MAX_OPERATIONS) {
                    fprintf(stderr, "Error: Too many input files (max %d)\n", MAX_OPERATIONS);
                    return 1;
                }
                args->input_files[count++] = argv[i++];
            }
            if (count != args->num_operations) {
                fprintf(stderr, "Error: Number of input files (%d) must match number of actions (%d)\n",
                        count, args->num_operations);
                return 1;
            }
        } else {
            fprintf(stderr, "Error: Unknown or misplaced argument '%s'\n", argv[i]);
            return 1;
        }
    }

    if (!found_data_size || !found_threads || !found_tsize || !found_flow || !found_input) {
        fprintf(stderr, "Error: Missing required arguments\n");
        fprintf(stderr, "Usage: %s --data_size <size> --threads <num> --tsize <size> "
                "--flow <action1> ... --input <file1> ...\n", argv[0]);
        return 1;
    }

    for (int i = 0; i < args->num_operations; i++) {
        if (strcmp(args->action[i], "insert") != 0 && strcmp(args->action[i], "delete") != 0) {
            fprintf(stderr, "Error: Invalid action '%s'. Only 'insert' and 'delete' are allowed.\n",
                    args->action[i]);
            return 1;
        }
    }

    return 0;
}

int preprocess(const char *filename, size_t *lineCount, size_t *totalDataSize) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        fprintf(stderr, "Error opening file '%s': %s\n", filename, strerror(errno));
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
    *metadata = (StringMetadata *)calloc(lineCount, sizeof(StringMetadata));
    if (!*metadata) {
        perror("Memory allocation failed for metadata");
        return 1;
    }

    *data = (char *)calloc(totalDataSize + lineCount, 1);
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
        fprintf(stderr, "Error opening file '%s': %s\n", filename, strerror(errno));
        return 1;
    }

    char line[1024];
    size_t data_offset = 0;
    size_t string_idx = 0;

    while (fgets(line, sizeof(line), file) && string_idx < lineCount) {
        size_t len = strlen(line);
        if (len > 0 && line[len - 1] == '\n') {
            line[len - 1] = '\0';
            len--;
        }

        if (len == 0) continue;

        memcpy(data + data_offset, line, len);
        data[data_offset + len] = '\0';

        metadata[string_idx].ptr = data + data_offset;
        metadata[string_idx].length = len;

        data_offset += len + 1;
        string_idx++;
    }

    fclose(file);
    return 0;
}


// --- Core Hash Table Logic ---

// Inserts a string into the hash table. Handles collisions and checks for true duplicates.
size_t insert_string(const char *str, size_t len, HashTableEntry *hashTable,
                     pthread_mutex_t *tableLocks, size_t tableSize,
                     int *collisionCount, pthread_mutex_t *collisionMutex,
                     bool *already_exists) {
    unsigned long hash_val = hash_string(str, len);
    size_t index = hash_val % tableSize;
    size_t original_index = index;
    bool collision_occurred = false;

    while (true) {
        pthread_mutex_lock(&tableLocks[index]);

        // Case 1: Slot is empty, we can insert here.
        if (hashTable[index].ptr == NULL || hashTable[index].ptr == DELETED_MARKER) {
            hashTable[index].ptr = str;
            hashTable[index].length = len;
            *already_exists = false;

            if (collision_occurred) {
                pthread_mutex_lock(collisionMutex);
                (*collisionCount)++;
                pthread_mutex_unlock(collisionMutex);
            }

            pthread_mutex_unlock(&tableLocks[index]);
            return index;
        }

        // Case 2: Slot is occupied. Check if it's a true duplicate.
        if (strings_equal(str, len, hashTable[index].ptr, hashTable[index].length)) {
            *already_exists = true;
            pthread_mutex_unlock(&tableLocks[index]);
            return index;
        }

        // Case 3: Slot is occupied by a different string (a true hash collision).
        pthread_mutex_unlock(&tableLocks[index]);
        collision_occurred = true;

        index = (index + 1) % tableSize;

        // Safety check: break if we've looped through the entire table.
        if (index == original_index) {
            fprintf(stderr, "Hash table is full!\n");
            exit(EXIT_FAILURE);
        }
    }
}

// Deletes a string from the hash table.
bool delete_string(const char *str, size_t len, HashTableEntry *hashTable,
                   pthread_mutex_t *tableLocks, size_t tableSize,
                   int *collisionCount, pthread_mutex_t *collisionMutex,
                   size_t *deleted_index) {
    unsigned long hash_val = hash_string(str, len);
    size_t index = hash_val % tableSize;
    size_t original_index = index;
    bool collision_occurred = false;

    while (true) {
        pthread_mutex_lock(&tableLocks[index]);

        // Case 1: Slot is empty, so the string was never here.
        if (hashTable[index].ptr == NULL) {
            pthread_mutex_unlock(&tableLocks[index]);
            return false;
        }

        // Case 2: Slot is not empty. Check if it's the string we want to delete.
        if (hashTable[index].ptr != DELETED_MARKER &&
            strings_equal(str, len, hashTable[index].ptr, hashTable[index].length)) {
            
            hashTable[index].ptr = DELETED_MARKER;
            hashTable[index].length = 0;
            *deleted_index = index;

            if (collision_occurred) {
                pthread_mutex_lock(collisionMutex);
                (*collisionCount)++;
                pthread_mutex_unlock(collisionMutex);
            }

            pthread_mutex_unlock(&tableLocks[index]);
            return true;
        }

        // Case 3: Slot is occupied by something else (or a tombstone). Continue probing.
        pthread_mutex_unlock(&tableLocks[index]);
        collision_occurred = true;

        index = (index + 1) % tableSize;

        if (index == original_index) {
            return false; // Cycled through the whole table.
        }
    }
}


// --- Multithreading ---

void* process_operations(void *arg) {
    ThreadArgs *args = (ThreadArgs *)arg;
    char local_buffer[131072];
    size_t local_offset = 0;

    for (size_t i = args->start_idx; i < args->end_idx; i++) {
        if (args->metadata[i].ptr == NULL || args->metadata[i].length == 0) {
            continue;
        }

        if (strcmp(args->operation, "insert") == 0) {
            bool already_exists;
            size_t index = insert_string(args->metadata[i].ptr, args->metadata[i].length,
                                       args->hashTable, args->tableLocks,
                                       args->tableSize, args->collisionCount,
                                       args->collisionMutex, &already_exists);

            int written = snprintf(local_buffer + local_offset,
                                 sizeof(local_buffer) - local_offset,
                                 "%s:%zu:%c,",
                                 args->metadata[i].ptr, index,
                                 already_exists ? 'T' : 'F');
            
            // Fix for -Wsign-compare warning
            if (written > 0 && (size_t)written < sizeof(local_buffer) - local_offset) {
                local_offset += written;
            }
        } else if (strcmp(args->operation, "delete") == 0) {
            size_t deleted_index;
            bool deleted = delete_string(args->metadata[i].ptr, args->metadata[i].length,
                                       args->hashTable, args->tableLocks,
                                       args->tableSize, args->collisionCount,
                                       args->collisionMutex, &deleted_index);
            int written;
            if (deleted) {
                written = snprintf(local_buffer + local_offset,
                                 sizeof(local_buffer) - local_offset,
                                 "%s:%zu:T,",
                                 args->metadata[i].ptr, deleted_index);
            } else {
                written = snprintf(local_buffer + local_offset,
                                 sizeof(local_buffer) - local_offset,
                                 "%s:F,",
                                 args->metadata[i].ptr);
            }
            
            if (written > 0 && (size_t)written < sizeof(local_buffer) - local_offset) {
                local_offset += written;
            }
        }
    }

    if (local_offset > 0) {
        pthread_mutex_lock(args->resultMutex);
        memcpy(args->results + *args->result_offset, local_buffer, local_offset);
        *args->result_offset += local_offset;
        pthread_mutex_unlock(args->resultMutex);
    }

    return NULL;
}


// --- Main Application Logic ---

void create_results_directory() {
#ifdef _WIN32
    mkdir("results");
#else
    mkdir("results", 0777);
#endif
}

int run_app(const ProgramArgs *args) {
    create_results_directory();

    size_t tableSize = args->tsize;
    HashTableEntry *hashTable = (HashTableEntry *)calloc(tableSize, sizeof(HashTableEntry));
    if (!hashTable) {
        perror("Memory allocation failed for hash table");
        return 1;
    }

    pthread_mutex_t *tableLocks = (pthread_mutex_t *)malloc(tableSize * sizeof(pthread_mutex_t));
    if (!tableLocks) {
        perror("Memory allocation failed for table locks");
        free(hashTable);
        return 1;
    }

    for (size_t i = 0; i < tableSize; i++) {
        pthread_mutex_init(&tableLocks[i], NULL);
    }

    pthread_mutex_t collisionMutex = PTHREAD_MUTEX_INITIALIZER;

    char flow_str[256] = "";
    for (int i = 0; i < args->num_operations; i++) {
        strcat(flow_str, args->action[i]);
        if (i < args->num_operations - 1) {
            strcat(flow_str, "_");
        }
    }

    char result_filename[512];
    snprintf(result_filename, sizeof(result_filename), "results/Results_HW2_MCC_030402_400104801_%zuK_%d_%zuK_%s.txt",
            args->data_size / 1000, args->threads, args->tsize / 1000, flow_str);

    FILE *result_file = fopen(result_filename, "w");
    if (!result_file) {
        perror("Error creating result file");
        for (size_t i = 0; i < tableSize; i++) pthread_mutex_destroy(&tableLocks[i]);
        free(tableLocks);
        free(hashTable);
        return 1;
    }

    for (int op = 0; op < args->num_operations; op++) {
        printf(">>> Action: %s on file: %s\n", args->action[op], args->input_files[op]);

        size_t lineCount = 0, totalDataSize = 0;
        if (preprocess(args->input_files[op], &lineCount, &totalDataSize) != 0) {
            fclose(result_file);
            for (size_t i = 0; i < tableSize; i++) pthread_mutex_destroy(&tableLocks[i]);
            free(tableLocks);
            free(hashTable);
            return 1;
        }

        if (lineCount == 0) {
            printf("File %s is empty.\n", args->input_files[op]);
            continue;
        }

        StringMetadata *metadata = NULL;
        char *data = NULL;
        if (allocate_memory(lineCount, totalDataSize, &metadata, &data) != 0) {
            // Cleanup and exit
            fclose(result_file);
            for (size_t i = 0; i < tableSize; i++) pthread_mutex_destroy(&tableLocks[i]);
            free(tableLocks);
            free(hashTable);
            return 1;
        }

        if (read_data(args->input_files[op], lineCount, metadata, data) != 0) {
            // Cleanup and exit
            free(metadata);
            free(data);
            fclose(result_file);
            for (size_t i = 0; i < tableSize; i++) pthread_mutex_destroy(&tableLocks[i]);
            free(tableLocks);
            free(hashTable);
            return 1;
        }

        int operationCollisionCount = 0;
        size_t result_buffer_size = lineCount * 512;
        char *results = (char *)calloc(result_buffer_size, 1);
        if (!results) {
            perror("Memory allocation failed for results");
            // Cleanup and exit
            free(metadata);
            free(data);
            fclose(result_file);
            for (size_t i = 0; i < tableSize; i++) pthread_mutex_destroy(&tableLocks[i]);
            free(tableLocks);
            free(hashTable);
            return 1;
        }

        size_t result_offset = 0;
        pthread_mutex_t resultMutex = PTHREAD_MUTEX_INITIALIZER;

        clock_t start_time = clock();

        int numThreads = (args->threads == 0) ? 1 : args->threads;

        if (numThreads == 1) {
            ThreadArgs targs = {0, lineCount, metadata, args->action[op], hashTable, tableLocks,
                                tableSize, &operationCollisionCount, &collisionMutex,
                                results, &result_offset, &resultMutex};
            process_operations(&targs);
        } else {
            pthread_t *threads = (pthread_t *)malloc((size_t)numThreads * sizeof(pthread_t));
            ThreadArgs *threadArgs = (ThreadArgs *)malloc((size_t)numThreads * sizeof(ThreadArgs));

            if (!threads || !threadArgs) {
                perror("Memory allocation failed for threads");
                // Cleanup and exit
                free(threads);
                free(threadArgs);
                free(results);
                free(metadata);
                free(data);
                fclose(result_file);
                for (size_t i = 0; i < tableSize; i++) pthread_mutex_destroy(&tableLocks[i]);
                free(tableLocks);
                free(hashTable);
                return 1;
            }

            size_t chunk_size = lineCount / (size_t)numThreads;
            size_t remaining = lineCount % (size_t)numThreads;
            size_t current_idx = 0;

            for (size_t i = 0; i < (size_t)numThreads; i++) { // Fixed -Wsign-compare
                threadArgs[i].start_idx = current_idx;
                threadArgs[i].end_idx = current_idx + chunk_size + (i < remaining ? 1 : 0);
                threadArgs[i].metadata = metadata;
                threadArgs[i].operation = args->action[op];
                threadArgs[i].hashTable = hashTable;
                threadArgs[i].tableLocks = tableLocks;
                threadArgs[i].tableSize = tableSize;
                threadArgs[i].collisionCount = &operationCollisionCount;
                threadArgs[i].collisionMutex = &collisionMutex;
                threadArgs[i].results = results;
                threadArgs[i].result_offset = &result_offset;
                threadArgs[i].resultMutex = &resultMutex;
                current_idx = threadArgs[i].end_idx;
                pthread_create(&threads[i], NULL, process_operations, &threadArgs[i]);
            }

            for (int i = 0; i < numThreads; i++) {
                pthread_join(threads[i], NULL);
            }

            free(threads);
            free(threadArgs);
        }

        clock_t end_time = clock();
        double execution_time = ((double)(end_time - start_time) / CLOCKS_PER_SEC) * 1000.0;

        fprintf(result_file, "Actions: %s\n", args->action[op]);
        fprintf(result_file, "ExecutionTime: %.2f ms\n", execution_time);
        fprintf(result_file, "NumberOfHandledCollision: %d\n", operationCollisionCount);

        if (result_offset > 0 && results[result_offset - 1] == ',') {
            results[result_offset - 1] = '\0';
        }
        fprintf(result_file, "%s\n", results);

        if (op < args->num_operations - 1) {
            fprintf(result_file, "\n");
        }

        printf("%s completed: %.2f ms, %d collisions\n",
               args->action[op], execution_time, operationCollisionCount);

        free(results);
        free(metadata);
        free(data);
        pthread_mutex_destroy(&resultMutex);
    }

    fclose(result_file);
    printf("Results saved to: %s\n", result_filename);

    for (size_t i = 0; i < tableSize; i++) {
        pthread_mutex_destroy(&tableLocks[i]);
    }
    pthread_mutex_destroy(&collisionMutex);

    free(tableLocks);
    free(hashTable);

    return 0;
}

int main(int argc, char *argv[]) {
    ProgramArgs args;
    if (parse_arguments(argc, argv, &args) != 0) {
        return 1;
    }

    return run_app(&args);
}
