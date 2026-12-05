#include "vector.h"
#include "../tools/logger.h"

void* vector_init(size_t element, size_t capacity) {
    Vector* self = (Vector*)malloc(
        element*capacity + sizeof(Vector)
    ); logger_assert(self == NULL);
    self->count = 0;
    self->element = element;
    self->capacity = capacity;
    return (void*)(self+1);
}
void vector_fini(void* vector) {
    if (vector) free(vector_self(vector));
}

size_t vector_push(void** vector) {
    Vector* self = vector_self(*vector);
    if (self->count >= self->capacity) {
        self->capacity *= 2;
        self = (Vector*)realloc(
            self,
            sizeof(Vector) +
            self->element*self->capacity
        ); logger_assert(self == NULL);
        *vector = self + 1;
    }
    return self->count++;
}
size_t vector_pop(void* vector) {
    Vector* self = vector_self(vector);
    return self->count ? --self->count : 0;
}

size_t vector_size(void* vector) {
    return vector_self(vector)->count;
}