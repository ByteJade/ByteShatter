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

size_t tls_request_segment(size_t size, size_t align, FILE* fp) {
    logger_log("Request tls (size %li, align %li)", size, align);
    if (align == 0) align = 1;
    size_t off = align_up(tls_size, align);
    size_t new_size = off + size;

    if (new_size > tls_size) {
        tls = (char*)realloc(tls, new_size);
        logger_assert(tls == NULL);

        memset(tls + tls_size, 0, new_size - tls_size);
        (void)fread(tls + off, 1, size, fp);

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
        size_t tcb_off = align_up(tls_size, TCB_ALIGN);

        char *mem = (char*)calloc(1, tcb_off + sizeof(Tcbhead));
        logger_assert(mem == NULL);
        if (tls_size) memcpy(mem, tls, tls_size);

        unique_tls = (Tcbhead *)(mem + tcb_off);
        unique_tls->tcb = unique_tls;
        unique_tls->dtv = NULL; // TODO: dtv init
        unique_tls->self = pthread_self();
    } else *inited = 0;
    return unique_tls;
}

void tls_fini_unique() {
    if (unique_tls) {
        size_t tcb_off = align_up(tls_size, TCB_ALIGN);
        free((char*)unique_tls - tcb_off);
        unique_tls = NULL;
    }
}