#include "overrides.h"
#include "manager.h"
#include "tls.h"
#include "../tools/logger.h"
#include <stdlib.h>
#include <string.h>

#define ftop (void*)(uintptr_t)

static const char* proc_self_exe = NULL;

void set_proc_self_exe(const char *path) {
    proc_self_exe = realpath(path, NULL);
}
char* my_realpath(const char *path, char *resolved_path) {
    if (strcmp(path, "/proc/self/exe") == 0) {
        if (resolved_path) {
            strcpy(resolved_path, proc_self_exe);
            return resolved_path;
        } else return strdup(proc_self_exe);
    }
    return realpath(path, resolved_path);
}
int my__dl_find_object(void) {
    logger_err("TODO: _dl_find_objec");
    return -1;
}

void* overrides_dlsym(const char* symname) {
    if (strcmp(symname, "dlsym") == 0) {
        return ftop manager_dlsym;
    } else if (strcmp(symname, "dlopen") == 0) {
        return ftop manager_dlopen;
    } else if (strcmp(symname, "dlclose") == 0) {
        return ftop manager_dlclose;
    } else if (strcmp(symname, "dlerror") == 0) {
        return ftop manager_dlerror;
    } else if (strcmp(symname, "realpath") == 0) {
        return ftop my_realpath;
    } else if (strcmp(symname, "_dl_find_object") == 0) {
        return ftop my__dl_find_object;
    } else if (strcmp(symname, "__tls_get_addr") == 0) {
        return ftop unique__tls_get_addr;
    }
    
    return NULL;
}