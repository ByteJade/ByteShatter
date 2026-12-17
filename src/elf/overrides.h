#ifndef OVERRIDES_H
#define OVERRIDES_H

void set_proc_self_exe(const char *path);

void* overrides_dlsym(const char* symname);

#endif