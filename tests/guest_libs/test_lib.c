#include <stdio.h>
#include "lib.h"

int main() {
    printf("%i\n", foo("main"));
    printf("%i\n", bar("main"));
    return 0;
}