#include "handler.h"
#include "debugger.h"
#include "../tools/logger.h"
#include "../compiler/cache.h"
#include "../compiler/encoder.h"
#include "../printers/printer_aarch64.h"
#include "../elf/manager.h"
#include "launcher.h"
#include <signal.h>
#include <stdint.h>
#include <unistd.h>

static struct sigaction sa_trap = {0};
static struct sigaction sa_sigint  = {0};
static struct sigaction sa_segv = {0};
static __thread void* signal_stack = NULL;
static __thread void* signal_stack_end = NULL;

Cache* _handler_get_cache_safe(uint32_t* pc, int safe) {
    Elf* elf = manager_dl_find_object((uint8_t*)pc);
    if (!elf) {
        if (safe) {
            logger_err("There is no loaded elf");
            logger_fatal();
        }
        return NULL;
    }
    return elf->cache;
}
uint32_t* _handler_compile(
    aarch64_sigcontext* sc, Cache* cache,
    uint32_t block_id) {
    uint32_t* target =  cache_compile(cache, block_id);
    logger_deb("found patch: %i", block_id);
    if (block_id == debugger_patch()) debugger_step(sc);
    return target;
}

void _handler_sigbrk(int sig, siginfo_t* info, void* ucontext) {
    (void)sig; (void)info;
    ucontext_t* ctx = (ucontext_t*)ucontext;
    aarch64_sigcontext* sc = (aarch64_sigcontext*)&ctx->uc_mcontext;
    
    uint32_t* pc = sc->pc;
    Cache* cache = _handler_get_cache_safe(pc, 1);
    cache_lock(cache);
    uint32_t instr = *pc;
    if ((instr&BR_M) == BRK) {
        int block_id = (instr >> 5) & 0xffff;
        emit_call(pc, _handler_compile(sc, cache, block_id));
    } else {
        logger_log("%p already patched\n", pc);
    }
    cache_unlock(cache);
}
size_t exec(void);

__asm__( // trampoline
    ".text\n"
    ".globl exec\n"
    ".type exec, @function\n"
    "exec:\n"

    // save used registers
    "stp x30, x28, [x18, #-16]!\n"
    "stp x23, x24, [x18, #-16]!\n"
    "stp x25, x26, [x18, #-16]!\n"
    // set tsp
    "mov x28, sp\n"
    // save trampoline buffer
    "mov x23, x18\n"
    // load target, tls
    "ldp x24, x25, [x18, #-16]!\n"
    // set tls
    "mov x18, x25\n"

    // call target
    "blr x24\n"
    // load sp
    "mov sp, x28\n"

    // load trampoline buffer
    "mov x18, x23\n"
    "ldp x25, x26, [x18], #16\n"
    "ldp x23, x24, [x18], #16\n"
    "ldp x30, x28, [x18], #16\n"

    // 0 arg
    "mov x0, x18\n"
    // delete buffer
    "stp x30, x8, [sp, #-16]!\n"
    "call free_stack_frame"
    "ldp x30, x8, [sp], #16\n"

    // return rax
    "mov x0, x8\n"
    "ret x30\n"
);
void _handler_sigsegv(int sig, siginfo_t* info, void* ucontext) {
    (void)info;
    ucontext_t* ctx = (ucontext_t*)ucontext;
    aarch64_sigcontext* sc = (aarch64_sigcontext*)&ctx->uc_mcontext;

    uint32_t* pc = sc->pc;
    Cache* cache = _handler_get_cache_safe(pc, 0);
    if (cache) {
        logger_deb("Found unhandled jump %p", pc);
        uint32_t block_id = cache_search(cache, (uint8_t*)pc);
        cache_lock(cache);
        sc->pc = (uint32_t*)exec;
        sc->regs[TLS] = (size_t)get_stack_frame(_handler_compile(sc, cache, block_id));
        cache_unlock(cache);
    } else {
        const char* name;
        if (sig == SIGBUS) name = "SIGBUS";
        else if (sig == SIGILL) name = "SIGILL";
        else name = "SIGSEGV";
        logger_err("%s", name);
        debugger_step(sc);
        sc_print_regs_host(sc);
        logger_fatal();
    }
}
void _handler_sigint(int sig, siginfo_t* info, void* ucontext) {
    (void)sig; (void)info;
    ucontext_t* ctx = (ucontext_t*)ucontext;
    aarch64_sigcontext* sc = (aarch64_sigcontext*)&ctx->uc_mcontext;
    if (!debugger_enabled())
        _exit(0);
    debugger_step(sc);
}
void handler_init(void) {
    sa_trap.sa_sigaction = _handler_sigbrk;
    sa_trap.sa_flags = SA_SIGINFO;
    sa_sigint.sa_sigaction = _handler_sigint;
    sa_sigint.sa_flags = SA_SIGINFO;
    sa_segv.sa_sigaction = _handler_sigsegv;
    sa_segv.sa_flags = SA_SIGINFO | SA_NODEFER;
    handler_setup_signals();
}
void handler_setup_signals(void) {
    sigaction(SIGTRAP, &sa_trap, NULL);
    sigaction(SIGSEGV, &sa_segv, NULL);
    sigaction(SIGILL, &sa_segv, NULL);
    sigaction(SIGBUS, &sa_segv, NULL);
    sigaction(SIGINT, &sa_sigint, NULL);
    sigaction(SIGQUIT, &sa_sigint, NULL);
}
int sc_get_flags(aarch64_sigcontext* sc) {
    return sc->pstate;
}
size_t sc_get_reg_host(aarch64_sigcontext* sc, const char* reg) {
    if (reg[0] == 'x') {
        int num;
        sscanf(reg+1, "%i", &num);
        return sc->regs[num];
    }
    if (reg[0] == 's' && reg[1] == 'p') return sc->sp;
    if (reg[0] == 'p' && reg[1] == 'c') return(size_t)sc->pc;
    return 0;
}
void sc_print_flags(aarch64_sigcontext* sc) {
    int pstate = sc_get_flags(sc);
    printf("Flags: N%i Z%i C%i V%i\n",
        NF(pstate),
        ZF(pstate),
        CF(pstate),
        VF(pstate)
    );
}
void sc_print_regs_host(aarch64_sigcontext* sc) {
    printf("pc: %p\n", sc->pc);
    for (int i = 0; i < 31; i++) {
        printf("X%i: %lX\n", i, sc->regs[i]);
    }
    printf("sp: %lX\n", sc->sp);
}