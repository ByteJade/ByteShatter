#ifndef CACHE_H
#define CACHE_H

#include <stdint.h>
#include <pthread.h>

typedef struct  {
    uint8_t* guest;
    uint32_t* host;
} Block;

typedef struct _Cache {
    uint32_t* host;
    size_t count;
    size_t count_prev;
    size_t capacity;

    size_t blocks_count;
    size_t blocks_capacity;
    Block* blocks; // TODO: use hash-table

    pthread_mutex_t mtx;
} Cache;

/* Initializes a JIT cache for guest and host code */
Cache* cache_init(uint8_t** guest, uint8_t* base, size_t size);
/* Destroys the JIT cache */
void cache_fini(Cache* cache);

/* Blocks cache writes for other threads */
void cache_lock(Cache* cache);
/* Starts a new cache block */
void cache_start_block(Cache* cache, uint32_t id);
/* Write data to cache (requires cache_lock) */
void cache_emit(Cache* cache, uint32_t data);
/* Finish a new cache block */
void cache_end_block(Cache* cache);
/* Unlocks cache writes for other threads */
void cache_unlock(Cache* cache);

/* Search block_id by guest */
uint32_t cache_search(Cache* cache, uint8_t* guest);
/* Get host address of block */
uint32_t* cache_get_address(Cache* cache, uint32_t block_id);
/* Compile block_id code */
uint32_t* cache_compile(Cache* cache, uint32_t block_id);
/* Get current host pointer */
uint32_t* cache_get_host(Cache* cache);
/* Get cache memory usage */
size_t cache_usage(Cache* cache);
/* Print last compiled block */
void cache_print(Cache* cache);

#endif