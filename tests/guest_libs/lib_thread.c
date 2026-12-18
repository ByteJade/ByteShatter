#include <stdio.h>

static __thread int thread0 = 10;
static __thread int thread1 = 20;

int bar(const char* arg) {
    printf("bar from %s\n", arg);
    return thread0;
}
int foo(const char* arg) {
    printf("foo from %s\n", arg);
    printf("%i\n", bar("foo"));
    return thread1;
}