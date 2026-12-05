#include "handler.h"
#include "../tools/logger.h"
#include "../compiler/cache.h"
#include "../elf/manager.h"
#include <stdint.h>
#include <unistd.h>

void _handler_sigsegv(int sig, siginfo_t* info, void* ucontext) {
    ucontext_t* ctx = (ucontext_t*)ucontext;
    struct sigcontext* sc = (struct sigcontext*)&ctx->uc_mcontext;

    uint8_t* pc = (uint8_t*)sc_get_pc(sc);
    Cache* cache = manager_dl_find_object(pc)->cache;
    if (cache) {
        logger_deb("Found unhandled jump %p", pc);
        uint32_t block_id = cache_search(cache, pc);
        uint32_t* target = cache_get_address(cache, block_id);
        if (!target) {
            target = cache_compile(cache, block_id);
        }
        sc_set_pc(sc, (size_t)target);
        return;
    }
    const char* name;
    if (sig == SIGBUS) name = "SIGBUS";
    else if (sig == SIGILL) name = "SIGILL";
    else name = "SIGSEGV";
    logger_err("%s", name);
    //debugger_step(sc);
    sc_print_regs_host(sc);
    _exit(0);
}
void _handler_sigint(int sig, siginfo_t* info, void* ucontext) {
    (void)sig; (void)info; (void)ucontext;
    //ucontext_t* ctx = (ucontext_t*)ucontext;
    //struct sigcontext* sc = (struct sigcontext*)&ctx->uc_mcontext;
    //if (!debugger_enabled())
        _exit(0);
    //debugger_step(sc);
}

void setup_signals(void) {
    // TODO
    struct sigaction sa_sigint  = {0};
    sa_sigint.sa_sigaction = _handler_sigint;
    sa_sigint.sa_flags = SA_SIGINFO;
    struct sigaction sa_segv = {0};
    sa_segv.sa_sigaction = _handler_sigsegv;
    sa_segv.sa_flags = SA_SIGINFO;

    sigaction(SIGSEGV, &sa_segv, NULL);
    sigaction(SIGILL, &sa_segv, NULL);
    sigaction(SIGINT, &sa_sigint, NULL);
    sigaction(SIGQUIT, &sa_sigint, NULL);
}

size_t sc_get_pc(struct sigcontext* sc) {
    #ifdef __aarch64__
    return sc->pc;
    #else
    return 0;
    #endif
}
void sc_set_pc(struct sigcontext* sc, size_t pc) {
    #ifdef __aarch64__
    sc->pc = pc;
    #endif
}
int sc_get_flags(struct sigcontext* sc) {
    #ifdef __aarch64__
    return sc->pstate;
    #else
    return 0;
    #endif
}
size_t sc_get_reg_host(struct sigcontext* sc, const char* reg) {
    #ifdef __aarch64__
    if (reg[0] == 'x') {
        int num;
        sscanf(reg+1, "%i", &num);
        return sc->regs[num];
    }
    if (reg[0] == 's' && reg[1] == 'p') return sc->sp;
    if (reg[0] == 'p' && reg[1] == 'c') return sc->pc;
    #endif
    return 0;
}
void sc_print_flags(struct sigcontext* sc) {
    int pstate = sc_get_flags(sc);
    printf("Flags: N%i Z%i C%i V%i\n",
        NF(pstate),
        ZF(pstate),
        CF(pstate),
        VF(pstate)
    );
}
void sc_print_regs_host(struct sigcontext* sc) {
    #ifdef __aarch64__
    printf("pc: %llX\n", sc->pc);
    for (int i = 0; i < 31; i++) {
        printf("X%i: %llX\n", i, sc->regs[i]);
    }
    printf("sp: %llX\n", sc->sp);
    #endif
}