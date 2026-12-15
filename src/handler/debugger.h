#ifndef DEBUGGER_H
#define DEBUGGER_H

#include <stdint.h>
#include "handler.h"

struct sigcontext;

void debugger_init(void);
void debugger_fini(void);
void debugger_step(aarch64_sigcontext* sc);
int debugger_enabled(void);
uint32_t debugger_patch(void);
int debugger_singlestep(void);

#endif