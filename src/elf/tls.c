#include "tls.h"
#include "../tools/tools.h"
#include "../tools/logger.h"
#include "../tools/vector.h"

static char *tls = NULL;
static size_t tls_size = 0;
static size_t* offsets = NULL;

void tls_init(void) {
    offsets = vector_init(sizeof(size_t), CAP_MIN);;
}
void tls_fini(void) {
    vector_fini(offsets);
    free(tls);
}

size_t tls_request_segment(size_t size, size_t align, FILE* fp) {
    if (align == 0) align = 1;
    size_t off = align_up(tls_size, align);
    size_t new_size = off + size;

    tls = (char*)realloc(tls, new_size);
    logger_assert(tls == NULL);

    memset(tls + tls_size, 0, new_size - tls_size);
    fread(tls + off, 1, size, fp);

    tls_size = new_size;
    size_t id = vector_push(vector_p(offsets));
    offsets[id] = off;
    return id;
}
size_t tls_get_segment_offset(size_t id) {
    return offsets[id];
}

void *tls_init_unique(void) {
    size_t tcb_off = align_up(tls_size, TCB_ALIGN);

    char *mem = (char*)calloc(1, tcb_off + sizeof(Tcbhead));
    logger_assert(mem == NULL);
    if (tls_size) memcpy(mem, tls, tls_size);

    Tcbhead *tcb = (Tcbhead *)(mem + tcb_off);
    tcb->tcb = tcb;
    tcb->dtv = NULL; // TODO: dtv init
    tcb->self = tcb;
    return tcb;
}

void tls_fini_unique(void *block) {
    size_t tcb_off = align_up(tls_size, TCB_ALIGN);
    free((char*)block - tcb_off);
}
