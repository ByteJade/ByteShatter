#include "stack.h"
#include "../tools/logger.h"
#include <string.h>
#include <sys/mman.h>

static size_t  stack_size = 0;
static void*   stack_base = NULL;
static char*   stack_down = NULL;
static size_t* stack_top  = NULL;

static int     stack_argc_len = 0;
static char*   stack_argv = NULL;

void push_str(const char* str) {
    push_arg((size_t)stack_down);
    size_t len = strlen(str) + 1;
    memcpy(stack_down, str, len);
    stack_down += len;
}
void push_arg(size_t arg) {
    *--stack_top = arg;
}

void stack_init(size_t size) {
    stack_size = size;
    stack_base = mmap(
        NULL, stack_size,
        PROT_READ | PROT_WRITE,
        MAP_STACK | MAP_ANON |
        MAP_PRIVATE | MAP_GROWSDOWN,
        -1, 0
    );
    logger_assert(stack_base == MAP_FAILED);
    stack_down = (char*)stack_base;
    stack_top = (size_t*)(stack_down + stack_size);
}
void stack_fini(void) {
    munmap(stack_base, stack_size);
}

void stack_setup(int argc, char** argv, char** envp) {
    int envpc = 0;
    while (envp[envpc]) envpc++;
    if ((envpc + argc)%2 == 0) push_arg(0);
    
    push_arg(0);
    while (*envp) push_str(*envp++);
    push_arg(0);
    stack_argv = stack_down;
    for (int i = argc-1; i >= 0; i--) {
        stack_argc_len += strlen(argv[i])+1;
        push_str(argv[i]);
    }
    push_arg(argc);
    logger_assert((size_t)stack_top % 16 != 0);
}
void* stack_get_top() {
    return stack_top;
}
char* stack_get_argv_len(int* len) {
    *len = stack_argc_len;
    return stack_argv;
}