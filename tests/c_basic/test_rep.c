#include <stdio.h>

void out(char* array, int sz) {
    for (int i = 0; i < sz; i++)
        printf("%i ", array[i]);
    printf("\n");
}

void test_rep(char *array0, char *array1, size_t sz) {
    __builtin_memset(array0, 0, sz);
    __builtin_memset(array1, 1, sz);
    array0[sz] = '\0';

    out(array0, sz);
    out(array1, sz);

    __builtin_memcpy(array0, array1, sz);

    out(array0, sz);

    if (__builtin_memcmp(array0, array1, sz) == 0) {
        printf("cmp passed\n");
    } else printf("cmp failed\n");

    if (__builtin_strlen(array0) == sz) {
        printf("len passed\n");
    } else printf("len failed\n");
}

int main(int argc, char **argv) {
    volatile size_t sz = 10;
    char array0[64];
    char array1[64];
    test_rep(array0, array1, sz);
    return 0;
}
