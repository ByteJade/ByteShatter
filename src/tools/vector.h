#ifndef VECTOR_H
#define VECTOR_H

#include <stdlib.h>

#define CAP_MIN 8
#define CAP_BIG 256

typedef struct {
    size_t count;
    size_t element;
    size_t capacity;
} Vector;


#define vector_self(vector) ((Vector*)vector - 1)
#define vector_p(vector) ((void**)&vector)

void* vector_init(size_t element, size_t capacity);
void vector_fini(void* vector);

size_t vector_push(void** vector);
size_t vector_pop(void* vector);

size_t vector_size(void* vector);

#endif