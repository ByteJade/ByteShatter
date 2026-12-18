#ifndef MANAGER_H
#define MANAGER_H

#include <dlfcn.h>
#include "loader.h"
#include "stack.h"
#include "tls.h"

typedef enum {
    DELETED,
    GUEST,
    NATIVE,
    WRAPPER,
} FileType;

typedef struct {
    FileType type;
    const char* name;
    size_t refs;
    void* handler;
} Library;

/* Compile guest block */
void* _manager_guest_fastcache(Elf* elf, uint8_t* symbol);
/* Enable lazy binding */
void manager_lazy_binding(void);
/* Check lazy binding */
int manager_is_lazy_binding(void);
/* Initializes the file manager */
void manager_init(void);
/* Destroys the file manager */
void manager_fini(void);

/* Open file by priority WRAPPER -> GUEST -> NATIVE */
Library* manager_dlopen(const char* filepath, int flags);
/* Сlose the file if there are no dependencies left */
void manager_dlclose(Library* handle);

int manager_is_noret(const char* name);
const char* manager_dl_get_plt(uint8_t* address);
/* Find out which guest file contains this address */
Elf* manager_dl_find_object(uint8_t* address, int host);
/* Get symbol from file by name */
uint8_t* manager_dlsym(Library* handle, const char* symname);
/* Get symbol from noself file by name */
uint8_t* manager_dlsym_noself(Elf* elf, const char* symname);

/* Returns a string with an error */
const char* manager_dlerror(void);
/* Overwrites all R_X86_64_COPY occurrences of native files */
void manager_dloverride(const char* symname, size_t target);

#endif