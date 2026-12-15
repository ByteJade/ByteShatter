#ifndef TLS_H
#define TLS_H

#include <stdlib.h>
#include <stdio.h>

#define TCB_ALIGN 64

typedef struct {
    unsigned long generation;
    char* modules[];
} Dtv;
typedef struct {
    void* tcb;
    Dtv* dtv;
    size_t self;
    int multiple_threads;
    int gscope_flag;
    size_t sysinfo;
    size_t stack_guard;
    size_t pointer_guard;
} Tcbhead;

void tls_init(void);
void tls_fini(void);

size_t tls_request_segment(size_t filesize, size_t memsize, size_t align, FILE* fp);
size_t tls_get_segment_offset(size_t id);

void* tls_init_unique(int* inited);
void tls_fini_unique(void);

#endif