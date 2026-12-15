#ifndef LAUNCHER_H
#define LAUNCHER_H

#include "handler.h"
#include "../elf/stack.h"

#define BUFS 10

typedef struct {
    int tls_inited;
    size_t data[BUFS];
} Buffer;

size_t* get_stack_frame(uint32_t* start);
void free_stack_frame(size_t* stack);

void launcher_init(void);
void launcher_fini(void);

void trampoline(void);
void launch(Stack* stack, void* address);
void set_program_name(Stack* stack);

#endif