#ifndef LAUNCHER_H
#define LAUNCHER_H
#include "handler.h"

void* execute(void* address);
void execute_from_context(aarch64_sigcontext* sc, void* address);
void launch(void* address);
void set_program_name(void);

#endif