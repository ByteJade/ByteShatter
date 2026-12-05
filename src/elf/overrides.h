#ifndef OVERRIDES_H
#define OVERRIDES_H

void set_proc_self_exe(const char *path);
char* my_realpath(const char *path, char *resolved_path);

void* overrides_dlsym(const char* symname);

#endif