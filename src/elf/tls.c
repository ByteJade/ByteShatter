#include "tls.h"
#include "../tools/tools.h"
#include "../tools/logger.h"

static char *tls = NULL;
static size_t tls_size = 0;

void tls_fini(void) {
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
    return off;
}

void *tls_init_unique(void) {
    size_t tcb_off = align_up(tls_size, TCB_ALIGN);

    char *mem = (char*)calloc(1, tcb_off + sizeof(Tcbhead));
    logger_assert(mem == NULL);
    if (tls_size) memcpy(mem, tls, tls_size);

    Tcbhead *tcb = (Tcbhead *)(mem + tcb_off);
    tcb->tcb = tcb;
    tcb->dtv = NULL;
    tcb->self = tcb;
    return tcb;
}

void tls_fini_unique(void *block) {
    size_t tcb_off = align_up(tls_size, TCB_ALIGN);
    free((char*)block - tcb_off);
}
