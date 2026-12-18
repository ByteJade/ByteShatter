#include <stdio.h>

int main (int argc, char** argv) {
    printf("argc: %i, argv:\n", argc);
    for (int argp = 0; argp < argc; argp++) {
        printf("%i: %s\n", argp, argv[argp]);
    }
}