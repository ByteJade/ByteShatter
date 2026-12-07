#ifndef HANDLER_H
#define HANDLER_H

#include <stdlib.h>
#include <stdint.h>
#include <signal.h>

#define NF(pstate) ((pstate >> 31) & 1)
#define ZF(pstate) ((pstate >> 30) & 1)
#define CF(pstate) ((pstate >> 29) & 1)
#define VF(pstate) ((pstate >> 28) & 1)

typedef struct {
    void* fault_address;
    size_t regs[31];
    size_t sp;
    uint32_t* pc;
    size_t pstate;
} aarch64_sigcontext;


void setup_signals(void);

void handler_init(void);

void sc_jump(aarch64_sigcontext* sc, uint32_t* pc);
int sc_get_flags(aarch64_sigcontext* sc);
size_t sc_get_reg_host(aarch64_sigcontext* sc, const char* reg);
void sc_print_flags(aarch64_sigcontext* sc);
void sc_print_regs_host(aarch64_sigcontext* sc);

#endif