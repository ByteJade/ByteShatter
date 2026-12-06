#include "cache.h"
#include "compiler.h"
#include "../tools/logger.h"
#include "../tools/vector.h"
#include "../printers/printer_aarch64.h"
#include <sys/mman.h>

Cache* cache_init(uint8_t** guest, uint8_t* base, size_t size) {
    Cache* cache = (Cache*)malloc(sizeof(Cache));
    logger_assert(cache == NULL);
    cache->count = 0;
    cache->count_prev = 0;
    cache->capacity = size;
    cache->blocks = (Block*)vector_init(sizeof(Block), CAP_BIG);
    pthread_mutex_init(&cache->mtx, NULL);
    void* map = mmap(
        base, size*2,
        PROT_READ | PROT_WRITE | PROT_EXEC,
        MAP_ANON | MAP_PRIVATE,
        -1, 0
    );
    logger_assert(map == MAP_FAILED);
    #ifdef __aarch64__
    mprotect(map, size, PROT_READ | PROT_WRITE);
    #endif
    cache->host = (uint32_t*)((uint8_t*)map + size);
    *guest = (uint8_t*)map;
    logger_log("Setup cache: %li bytes", size);
    return cache;
}
void cache_fini(Cache* cache) {
    if (cache) {
        // segmentation fault without libc wrapper
        // due to native libc registering unnecessary deconstructors
        //munmap(cache->host - cache->capacity, cache->capacity*2);
        vector_fini(cache->blocks);
        pthread_mutex_destroy(&cache->mtx);
        free(cache);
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
    int end = vector_size(cache->blocks);
    Block* block = NULL;
    for (int i = 0; i < end; i++) {
        block = cache->blocks + i;
        if (block->guest == guest)
            return i;
    }
    uint32_t block_id = vector_push(vector_p(cache->blocks));
    block = cache->blocks + block_id;
    block->guest = guest;
    block->host = NULL;
    return block_id;
}
uint32_t* cache_get_address(Cache* cache, uint32_t block_id) {
    return cache->blocks[block_id].host;
}
uint32_t* cache_compile(Cache* cache, uint32_t block_id, int save) {
    Block* block = cache->blocks + block_id;
    if (!block->host) {
        compiler_t* compiler = compiler_init();
        compiler_set_savemode(compiler, save); 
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
           vector_size(cache->blocks) * sizeof(Block);
}
void cache_print(Cache* cache) {
    for (uint32_t i = cache->count_prev; i < cache->count; i++) {
        uint32_t buf = cache->host[i];
        printf("%li %X: ", i - cache->count_prev, buf);
        print_aarch64(buf);
    }
}