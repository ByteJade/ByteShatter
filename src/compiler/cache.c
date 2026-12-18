#include "cache.h"
#include "compiler.h"
#include "../tools/tools.h"
#include "../tools/logger.h"
#include "../printers/printer_aarch64.h"
#include <stdint.h>
#include <sys/mman.h>

Cache* cache_init(uint8_t** guest, uint8_t* base, size_t size) {
    // allocate shared memory ([guest], [cache header], [host])
    void* g = alloc_shared(base, size+size);
    Cache* cache = (Cache*)((uint8_t*)g + size);
    uint32_t* h = (uint32_t*)((uint8_t*)cache + sizeof(Cache));
    #ifdef __aarch64__
    mprotect(cache, size, PROT_HOST); // host - executable
    #else
    mprotect(g, size, PROT_HOST); // guest - executable
    #endif
    // setup cache
    cache->count = 0;
    cache->count_prev = 0;
    cache->capacity = size / sizeof(uint32_t);
    cache->blocks_count = 0;
    cache->blocks_capacity = PAGE_SIZE;
    cache->blocks = alloc_shared(NULL, PAGE_SIZE);
    cache->host = (uint32_t*)(h);
    pthread_mutex_init(&cache->mtx, NULL);
    // return guest
    *guest = (uint8_t*)g;
    logger_log("Setup cache: %li bytes at %p", size, h);
    return cache;
}
void cache_fini(Cache* cache) {
    if (cache) {
        // TODO: save to file
        pthread_mutex_destroy(&cache->mtx);
        munmap(cache->blocks, cache->blocks_capacity);
        munmap(cache->host - cache->capacity, cache->capacity*sizeof(uint32_t)*2);
    }
}

void cache_lock(Cache* cache) {
    pthread_mutex_lock(&cache->mtx);
}
void cache_start_block(Cache* cache, uint32_t block_id) {
    cache->blocks[block_id].host = cache->host + cache->count;
    cache->count_prev = cache->count;
}
void cache_emit(Cache* cache, uint32_t data) {
    if (cache->count >= cache->capacity) {
        logger_err("Cache overflow");
        logger_fatal();
    }
    cache->host[cache->count++] = data;
}
void cache_end_block(Cache* cache) {
    void* start = cache->host + cache->count_prev;
    void* end = cache->host + cache->count;
    __builtin___clear_cache(start, end);
}
void cache_unlock(Cache* cache) {
    pthread_mutex_unlock(&cache->mtx);
}

uint32_t cache_search(Cache* cache, uint8_t* guest) {
    // already exist - return
    int end = cache->blocks_count;
    Block* block = NULL;
    for (int i = 0; i < end; i++) {
        block = cache->blocks + i;
        if (block->guest == guest)
            return i;
    }
    // check and reallocate shared memory
    uint32_t block_id = cache->blocks_count++;
    if (cache->blocks_count*sizeof(Block) >= cache->blocks_capacity) {
        size_t prev_size = cache->blocks_capacity;
        cache->blocks_capacity *= 2;
        cache->blocks = realloc_shared(cache->blocks, prev_size, cache->blocks_capacity);
    }
    // setup block
    block = cache->blocks + block_id;
    block->guest = guest;
    block->host = NULL;
    return block_id;
}
uint32_t* cache_get_address(Cache* cache, uint32_t block_id) {
    return cache->blocks[block_id].host;
}
uint32_t* cache_compile(Cache* cache, uint32_t block_id) {
    Block* block = cache->blocks + block_id;
    if (!block->host) {
        compiler_t* compiler = compiler_init();
        block->host = compiler_step(compiler, cache, block->guest);
        compiler_fini(compiler);
    }
    return block->host;
}
uint32_t* cache_get_host(Cache* cache) {
    return cache->host + cache->count;
}
size_t cache_usage(Cache* cache) {
    return sizeof(Cache) + cache->count * sizeof(uint32_t) +
           cache->blocks_count * sizeof(Block);
}
void cache_print(Cache* cache) {
    for (uint32_t i = cache->count_prev; i < cache->count; i++) {
        uint32_t buf = cache->host[i];
        printf("%li %X: ", i - cache->count_prev, buf);
        print_aarch64(buf);
    }
}