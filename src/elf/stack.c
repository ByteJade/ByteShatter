#include "stack.h"
#include "../tools/logger.h"
#include <string.h>
#include <sys/mman.h>

void push_str(Stack* stack, const char* str) {
    push_arg(stack, (size_t)stack->stack_down);
    size_t len = strlen(str) + 1;
    memcpy(stack->stack_down, str, len);
    stack->stack_down += len;
}
void push_arg(Stack* stack, size_t arg) {
    *--stack->stack_top = arg;
}

Stack* stack_init(size_t size) {
    Stack* stack = (Stack*)malloc(sizeof(Stack));
    logger_assert(stack == NULL);
    stack->stack_size = size;
    stack->stack_base = malloc(stack->stack_size);
    logger_assert(stack->stack_base == NULL);
    stack->stack_down = (char*)stack->stack_base;
    stack->stack_top = (size_t*)(stack->stack_down + stack->stack_size);
    return stack;
}
void stack_fini(Stack* stack) {
    munmap(stack->stack_base, stack->stack_size);
    free(stack);
}

void stack_setup(Stack* stack, int argc, char** argv, char** envp) {
    int envpc = 0;
    while (envp[envpc]) envpc++;
    if ((envpc + argc)%2 == 0) push_arg(stack, 0);
    
    push_arg(stack, 0);
    while (*envp) push_str(stack, *envp++);
    push_arg(stack, 0);
    stack->stack_argv = stack->stack_down;
    for (int i = argc-1; i >= 0; i--) {
        stack->stack_argc_len += strlen(argv[i])+1;
        push_str(stack, argv[i]);
    }
    push_arg(stack, argc);
    logger_assert((size_t)stack->stack_top % 16 != 0);
}
void* stack_get_top(Stack* stack) {
    return stack->stack_top;
}
char* stack_get_argv_len(Stack* stack, int* len) {
    *len = stack->stack_argc_len;
    return stack->stack_argv;
}