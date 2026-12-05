#ifndef STACK_H
#define STACK_H

#include <stdlib.h>

#define STACK_SIZE 0x100000

/* Push the string pointer to the top of the stack
   and the string to the front of the stack */
void push_str(const char* str);
/* Push the value onto the top of the stack */
void push_arg(size_t arg);

/* Initializes the stack */
void stack_init(size_t size);
/* Destroys the stack */
void stack_fini(void);

/* Fill the stack with argc, argv, and envp */
void stack_setup(int argc, char** argv, char** envp);
/* Return the pointer to the top of the stack */
void* stack_get_top();
/* Return the pointer to the argv strings and and their len */
char* stack_get_argv_len(int* len);

#endif