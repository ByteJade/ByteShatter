#include "tls.h"
#include "../tools/tools.h"
#include "../tools/logger.h"
#include "../tools/vector.h"
#include "../../wrappers/wrapper.h"
#include <pthread.h>

static char* tls = NULL;
static size_t tls_size = 0;
__thread Tcbhead* unique_tls = NULL;
Dtv dtv;

void tls_init(void) {
    dtv.generation = 0;
    dtv.modules = vector_init(sizeof(size_t), CAP_MIN);
}
void tls_fini(void) {
    vector_fini(dtv.modules);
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
    dtv.generation++;
    size_t id = vector_push(vector_p(dtv.modules));
    dtv.modules[id] = off;
    return id;
}
size_t tls_get_segment_offset(size_t id) {
    return dtv.modules[id] - align_up(tls_size, TLC_ALIGN);;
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
        unique_tls->dtv = &dtv;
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

void* unique__tls_get_addr(tls_index *ti) {
    void* ret = NULL;
    if (ti->ti_module >= dtv.generation) {
        logger_err("__tls_get_addr bad id: %lu", ti->ti_module);
    } else {
        char* module_base = (char*)unique_tls + tls_get_segment_offset(ti->ti_module);
        ret = module_base + ti->ti_offset;
    }
    WRAPPED_RET(ret);
    return ret;
}