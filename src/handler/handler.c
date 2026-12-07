#include "handler.h"
#include "debugger.h"
#include "../tools/logger.h"
#include "../compiler/cache.h"
#include "../compiler/encoder.h"
#include "../elf/manager.h"
#include "../elf/tls.h"
#include <stdint.h>
#include <unistd.h>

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

void _handler_sigbrk(int sig, siginfo_t* info, void* ucontext) {
    (void)sig; (void)info;
    ucontext_t* ctx = (ucontext_t*)ucontext;
    aarch64_sigcontext* sc = (aarch64_sigcontext*)&ctx->uc_mcontext;
    
    uint32_t* pc = sc->pc;
    int block_id = (*pc >> 5) & 0xffff;
    if (block_id == 0) {
        debugger_step(sc);
    } else {
        Cache* cache = _handler_get_cache_safe(pc, 1);
        cache_lock(cache);
        uint32_t* target = cache_get_address(cache, block_id);
        if (!target) {
            target = cache_compile(cache, block_id, 0);
        }
        emit_call((uint32_t*)pc, target);
        cache_unlock(cache);
        logger_deb("found patch: %i", block_id);
        if (block_id == debugger_patch()) debugger_step(sc);
    }
}
void _handler_sigsegv(int sig, siginfo_t* info, void* ucontext) {
    ucontext_t* ctx = (ucontext_t*)ucontext;
    aarch64_sigcontext* sc = (aarch64_sigcontext*)&ctx->uc_mcontext;

    uint32_t* pc = sc->pc;
    Cache* cache = _handler_get_cache_safe(pc, 0);
    if (cache) {
        logger_deb("Found unhandled jump %p", pc);
        cache_lock(cache);
        uint32_t block_id = cache_search(cache, (uint8_t*)pc);
        uint32_t* target = cache_get_address(cache, block_id);
        if (!target) {
            target = cache_compile(cache, block_id, 1);
        }
        cache_unlock(cache);
        sc_jump(sc, target);
        if (block_id == debugger_patch()) debugger_step(sc);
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
    (void)sig; (void)info; (void)ucontext;
    ucontext_t* ctx = (ucontext_t*)ucontext;
    aarch64_sigcontext* sc = (aarch64_sigcontext*)&ctx->uc_mcontext;
    if (!debugger_enabled())
        _exit(0);
    debugger_step(sc);
}

void setup_signals(void) {
    struct sigaction sa_trap = {0};
    sa_trap.sa_sigaction = _handler_sigbrk;
    sa_trap.sa_flags = SA_SIGINFO;
    struct sigaction sa_sigint  = {0};
    sa_sigint.sa_sigaction = _handler_sigint;
    sa_sigint.sa_flags = SA_SIGINFO;
    struct sigaction sa_segv = {0};
    sa_segv.sa_sigaction = _handler_sigsegv;
    sa_segv.sa_flags = SA_SIGINFO;

    sigaction(SIGTRAP, &sa_trap, NULL);
    sigaction(SIGSEGV, &sa_segv, NULL);
    sigaction(SIGILL, &sa_segv, NULL);
    sigaction(SIGBUS, &sa_segv, NULL);
    sigaction(SIGINT, &sa_sigint, NULL);
    sigaction(SIGQUIT, &sa_sigint, NULL);
}

void sc_jump(aarch64_sigcontext* sc, uint32_t* pc) {
    sc->regs[TLS] = (size_t)tls_init_unique();
    sc->regs[TSP] = sc->sp;
    sc->pc = pc;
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