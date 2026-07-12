#include "cacheSim.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>

// DRAM size: 1MB
#define DRAM_SIZE 1048576

// L1 Cache: 64 Bytes, 2-way, block size 16
// Sets = 64 / (16 * 2) = 2
#define L1_BLOCK_SIZE 16
#define L1_ASSOC 2
#define L1_SETS 2

// L2 Cache: 256 Bytes, 4-way, block size 16
// Sets = 256 / (16 * 4) = 4
#define L2_BLOCK_SIZE 16
#define L2_ASSOC 4
#define L2_SETS 4

// Global DRAM (1MB)
unsigned char *DRAM;

// Cache declarations
cacheBlock L1_cache[L1_SETS][L1_ASSOC];
cacheBlock L2_cache[L2_SETS][L2_ASSOC];

// FIFO counters for replacement
static int L1_FIFO_counter[L1_SETS];
static int L2_FIFO_counter[L2_SETS];

// Statistics
static int hits = 0;
static int misses = 0;
static int evictions = 0;

// Global cycle counter for timestamp (if needed)
long cycles = 0;

// ============================================================
// Helper Functions
// ============================================================

void init_DRAM() {
    DRAM = (unsigned char*)malloc(DRAM_SIZE);
    if (DRAM == NULL) {
        printf("Error: Failed to allocate DRAM\n");
        exit(1);
    }
    memset(DRAM, 0, DRAM_SIZE);
}

void printCache() {
    printf("\n=== L1 Cache ===\n");
    for (int set = 0; set < L1_SETS; set++) {
        printf("Set %d: ", set);
        for (int way = 0; way < L1_ASSOC; way++) {
            if (L1_cache[set][way].tag != 0 || L1_cache[set][way].data[0] != 0) {
                printf(" | Tag: 0x%X", L1_cache[set][way].tag);
            } else {
                printf(" | Empty");
            }
        }
        printf("\n");
    }
    
    printf("\n=== L2 Cache ===\n");
    for (int set = 0; set < L2_SETS; set++) {
        printf("Set %d: ", set);
        for (int way = 0; way < L2_ASSOC; way++) {
            if (L2_cache[set][way].tag != 0 || L2_cache[set][way].data[0] != 0) {
                printf(" | Tag: 0x%X", L2_cache[set][way].tag);
            } else {
                printf(" | Empty");
            }
        }
        printf("\n");
    }
    printf("\n");
}

// ============================================================
// Part 1: Getting Tags, SetID & Performing Cache Lookup (20 pts)
// ============================================================

// L1 Set ID: bit 4 (since offset is 4 bits, set is 1 bit)
unsigned int getL1SetID(uint32_t address) {
    return (address >> 4) & 0x1;
}

// L1 Tag: bits 5 through 31 (32 - 4 - 1 = 27 bits)
unsigned int getL1Tag(uint32_t address) {
    return address >> 5;
}

// L2 Set ID: bits 4-5 (since offset is 4 bits, set is 2 bits)
unsigned int getL2SetID(uint32_t address) {
    return (address >> 4) & 0x3;
}

// L2 Tag: bits 6 through 31 (32 - 4 - 2 = 26 bits)
unsigned int getL2Tag(uint32_t address) {
    return address >> 6;
}

// L1 Lookup
int L1lookup(uint32_t address) {
    uint32_t tag = getL1Tag(address);
    uint32_t setID = getL1SetID(address);
    
    for (int way = 0; way < L1_ASSOC; way++) {
        if (L1_cache[setID][way].tag == tag) {
            return 1;  // Hit
        }
    }
    return 0;  // Miss
}

// L2 Lookup
int L2lookup(uint32_t address) {
    uint32_t tag = getL2Tag(address);
    uint32_t setID = getL2SetID(address);
    
    for (int way = 0; way < L2_ASSOC; way++) {
        if (L2_cache[setID][way].tag == tag) {
            return 1;  // Hit
        }
    }
    return 0;  // Miss
}

// ============================================================
// Part 2: FIFO Cache Implementation (20 pts)
// ============================================================

// Get FIFO index for L1 replacement
static int getL1FIFOIndex(int setID) {
    int idx = L1_FIFO_counter[setID] % L1_ASSOC;
    L1_FIFO_counter[setID]++;
    return idx;
}

// Get FIFO index for L2 replacement
static int getL2FIFOIndex(int setID) {
    int idx = L2_FIFO_counter[setID] % L2_ASSOC;
    L2_FIFO_counter[setID]++;
    return idx;
}

// Insert block into L1 cache with FIFO
static void insertL1(uint32_t address, uint32_t data) {
    uint32_t tag = getL1Tag(address);
    uint32_t setID = getL1SetID(address);
    uint32_t offset = address & 0xF;
    
    // Check if already in cache
    for (int way = 0; way < L1_ASSOC; way++) {
        if (L1_cache[setID][way].tag == tag) {
            L1_cache[setID][way].data[offset] = data & 0xFF;
            L1_cache[setID][way].timeStamp = cycles;
            return;
        }
    }
    
    // Find empty slot first
    for (int way = 0; way < L1_ASSOC; way++) {
        if (L1_cache[setID][way].tag == 0) {
            L1_cache[setID][way].tag = tag;
            L1_cache[setID][way].data[offset] = data & 0xFF;
            L1_cache[setID][way].timeStamp = cycles;
            return;
        }
    }
    
    // All slots full - FIFO eviction
    int idx = getL1FIFOIndex(setID);
    evictions++;
    
    L1_cache[setID][idx].tag = tag;
    memset(L1_cache[setID][idx].data, 0, 16);
    L1_cache[setID][idx].data[offset] = data & 0xFF;
    L1_cache[setID][idx].timeStamp = cycles;
}

// Insert block into L2 cache with FIFO
static void insertL2(uint32_t address, uint32_t data) {
    uint32_t tag = getL2Tag(address);
    uint32_t setID = getL2SetID(address);
    uint32_t offset = address & 0xF;
    
    // Check if already in cache
    for (int way = 0; way < L2_ASSOC; way++) {
        if (L2_cache[setID][way].tag == tag) {
            L2_cache[setID][way].data[offset] = data & 0xFF;
            L2_cache[setID][way].timeStamp = cycles;
            return;
        }
    }
    
    // Find empty slot first
    for (int way = 0; way < L2_ASSOC; way++) {
        if (L2_cache[setID][way].tag == 0) {
            L2_cache[setID][way].tag = tag;
            L2_cache[setID][way].data[offset] = data & 0xFF;
            L2_cache[setID][way].timeStamp = cycles;
            return;
        }
    }
    
    // All slots full - FIFO eviction
    int idx = getL2FIFOIndex(setID);
    evictions++;
    
    L2_cache[setID][idx].tag = tag;
    memset(L2_cache[setID][idx].data, 0, 16);
    L2_cache[setID][idx].data[offset] = data & 0xFF;
    L2_cache[setID][idx].timeStamp = cycles;
}

// Read request with FIFO replacement
uint32_t read_fifo(uint32_t address) {
    uint32_t offset = address & 0xF;
    uint32_t data = 0;
    
    // Check L1 first
    if (L1lookup(address)) {
        hits++;
        // Read from L1
        uint32_t tag = getL1Tag(address);
        uint32_t setID = getL1SetID(address);
        for (int way = 0; way < L1_ASSOC; way++) {
            if (L1_cache[setID][way].tag == tag) {
                L1_cache[setID][way].timeStamp = cycles;
                return L1_cache[setID][way].data[offset];
            }
        }
    }
    
    // L1 Miss - Check L2
    misses++;
    if (L2lookup(address)) {
        // L2 Hit - bring block to L1
        uint32_t tag = getL2Tag(address);
        uint32_t setID = getL2SetID(address);
        uint8_t block[16];
        
        // Read from L2
        for (int way = 0; way < L2_ASSOC; way++) {
            if (L2_cache[setID][way].tag == tag) {
                data = L2_cache[setID][way].data[offset];
                L2_cache[setID][way].timeStamp = cycles;
                // Copy entire block
                memcpy(block, L2_cache[setID][way].data, 16);
                break;
            }
        }
        
        // Bring entire block to L1
        uint32_t base_addr = address & ~0xF;
        for (int i = 0; i < 16; i++) {
            insertL1(base_addr + i, block[i]);
        }
        return data;
    }
    
    // L2 Miss - load from DRAM
    data = DRAM[address];
    
    // Insert into L2 first (inclusive cache)
    insertL2(address, data);
    
    // Then insert into L1
    insertL1(address, data);
    
    return data;
}

// ============================================================
// Part 3: Handling Writes (10 pts)
// ============================================================

// Write-through cache with inclusive update
void write(uint32_t address, uint32_t data) {
    uint32_t offset = address & 0xF;
    uint8_t byte_data = data & 0xFF;
    
    // Write to DRAM first (write-through)
    DRAM[address] = byte_data;
    
    // Update L2 cache (if present)
    uint32_t l2Tag = getL2Tag(address);
    uint32_t l2SetID = getL2SetID(address);
    int foundInL2 = 0;
    
    for (int way = 0; way < L2_ASSOC; way++) {
        if (L2_cache[l2SetID][way].tag == l2Tag) {
            L2_cache[l2SetID][way].data[offset] = byte_data;
            L2_cache[l2SetID][way].timeStamp = cycles;
            foundInL2 = 1;
            break;
        }
    }
    
    // If not in L2, insert it
    if (!foundInL2) {
        insertL2(address, byte_data);
    }
    
    // Update L1 cache (if present)
    uint32_t l1Tag = getL1Tag(address);
    uint32_t l1SetID = getL1SetID(address);
    int foundInL1 = 0;
    
    for (int way = 0; way < L1_ASSOC; way++) {
        if (L1_cache[l1SetID][way].tag == l1Tag) {
            L1_cache[l1SetID][way].data[offset] = byte_data;
            L1_cache[l1SetID][way].timeStamp = cycles;
            foundInL1 = 1;
            break;
        }
    }
    
    // If not in L1, insert it
    if (!foundInL1) {
        insertL1(address, byte_data);
    }
    
    cycles++;
}

// ============================================================
// Main Function - Reads Trace File
// ============================================================

int main(int argc, char **argv) {
    FILE *trace;
    char line[256];
    int readWrite;
    uint32_t address, data;
    
    if (argc < 2) {
        printf("Usage: %s <trace_file>\n", argv[0]);
        return 1;
    }
    
    // Initialize DRAM
    init_DRAM();
    
    // Initialize cache with zeros
    memset(L1_cache, 0, sizeof(L1_cache));
    memset(L2_cache, 0, sizeof(L2_cache));
    
    // Initialize FIFO counters
    for (int i = 0; i < L1_SETS; i++) L1_FIFO_counter[i] = 0;
    for (int i = 0; i < L2_SETS; i++) L2_FIFO_counter[i] = 0;
    
    // Reset statistics
    hits = 0;
    misses = 0;
    evictions = 0;
    cycles = 0;
    
    // Open trace file
    trace = fopen(argv[1], "r");
    if (!trace) {
        printf("Error: Could not open trace file '%s'\n", argv[1]);
        return 1;
    }
    
    // Process trace file
    while (fgets(line, sizeof(line), trace)) {
        // Skip comments and empty lines
        if (line[0] == '#' || line[0] == '\n') continue;
        
        // Parse: [0/1] [address] [data]
        if (sscanf(line, "%d %x %x", &readWrite, &address, &data) == 3) {
            if (readWrite == 0) {
                // Read request
                read_fifo(address);
            } else {
                // Write request
                write(address, data);
            }
            cycles++;
        }
    }
    
    fclose(trace);
    
    // Print statistics
    printf("hits:%d misses:%d evictions:%d\n", hits, misses, evictions);
    
    // Print cache contents (optional)
    // printCache();
    
    free(DRAM);
    return 0;
}



