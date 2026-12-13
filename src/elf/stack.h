#ifndef STACK_H
#define STACK_H

#include <stdlib.h>

#define STACK_SIZE 0x100000

typedef struct {
    size_t* stack_top;
    char*   stack_down;
    
    size_t  stack_size;
    void*   stack_base;
    int     stack_argc_len;
    char*   stack_argv;
} Stack;

/* Push the string pointer to the top of the stack
   and the string to the front of the stack */
void push_str(Stack* stack, const char* str);
/* Push the value onto the top of the stack */
void push_arg(Stack* stack, size_t arg);

/* Initializes the stack */
Stack* stack_init(size_t size);
/* Destroys the stack */
void stack_fini(Stack* stack);

/* Fill the stack with argc, argv, and envp */
void stack_setup(Stack* stack, int argc, char** argv, char** envp);
/* Return the pointer to the top of the stack */
void* stack_get_top(Stack* stack);
/* Return the pointer to the argv strings and and their len */
char* stack_get_argv_len(Stack* stack, int* len);

#endif