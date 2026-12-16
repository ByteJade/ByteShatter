#include "tls.h"
#include "../tools/tools.h"
#include "../tools/logger.h"
#include "../tools/vector.h"
#include <pthread.h>

static char* tls = NULL;
static size_t tls_size = 0;
static size_t* offsets = NULL;
__thread Tcbhead* unique_tls = NULL;

void tls_init(void) {
    offsets = vector_init(sizeof(size_t), CAP_MIN);
}
void tls_fini(void) {
    vector_fini(offsets);
    free(tls);
}

size_t tls_request_segment(size_t filesize, size_t memsize, size_t align, FILE* fp) {
    logger_log("Request tls (size %li, align %li)", memsize, align);
    size_t off = align_up(tls_size, align ? align : 1);
    size_t new_size = off + memsize;
    if (new_size > tls_size) {
        tls = realloc(tls, new_size);
        logger_assert(tls == NULL);
        memset(tls + tls_size, 0, new_size - tls_size);
        void* dst = tls + off;
        if (filesize) fread(dst, 1, filesize, fp);
        if (filesize != memsize) memset((char*)dst + filesize, 0, memsize - filesize);
        tls_size = new_size;
    }
    size_t id = vector_push(vector_p(offsets));
    offsets[id] = off;
    return id;
}
size_t tls_get_segment_offset(size_t id) {
    return offsets[id];
}

void* tls_init_unique(int* inited) {
    if (!unique_tls) {
        *inited = 1;
        logger_log("Create unique tls (size %li)", tls_size);
        size_t tls_block_size = align_up(tls_size, TLC_ALIGN);
        char* mem = calloc(1, tls_block_size + sizeof(Tcbhead));
        logger_assert(mem == NULL);
        if (tls_size) memcpy(mem, tls, tls_size);

        unique_tls = (Tcbhead*)(mem + tls_block_size);
        unique_tls->tcb = unique_tls;
        unique_tls->dtv = NULL;
        unique_tls->self = pthread_self();
    } else *inited = 0;
    return unique_tls;
}

void tls_fini_unique(void) {
    if (unique_tls) {
        size_t tls_block_size = align_up(tls_size, TLC_ALIGN);
        logger_log("Delete unique tls (size %li)", tls_size);
        free((char*)unique_tls - tls_block_size);
        unique_tls = NULL;
    }
}
