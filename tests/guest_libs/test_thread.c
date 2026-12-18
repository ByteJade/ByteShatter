#include <stdio.h>
#include "lib.h"

static __thread int thread0 = 30;
static __thread int thread1 = 40;

int main() {
    printf("%i\n", foo("main"));
    printf("%i\n", bar("main"));
    printf("%i\n", thread0);
    printf("%i\n", thread1);
    return 0;
}