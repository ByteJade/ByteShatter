#ifndef LAUNCHER_H
#define LAUNCHER_H

#include "handler.h"
#include "../elf/stack.h"

typedef struct {
    size_t data[8];
} Buffer;

Buffer* get_stack_frame(uint32_t* start);
void free_stack_frame(Buffer* stack);

void launcher_init(void);
void launcher_fini(void);

void launch(Stack* stack, void* address);
void set_program_name(Stack* stack);

#endif