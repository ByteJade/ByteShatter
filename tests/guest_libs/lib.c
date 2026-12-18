#include <stdio.h>

int bar(const char* arg) {
    printf("bar from %s\n", arg);
    return 1;
}
int foo(const char* arg) {
    printf("foo from %s\n", arg);
    printf("%i\n", bar("foo"));
    return 0;
}