#include "launcher.h"
#include "handler.h"
#include "../tools/logger.h"
#include "../tools/tools.h"
#include "../elf/overrides.h"
#include "../elf/stack.h"
#include "../elf/tls.h"
#include <stdint.h>
#include <sys/wait.h>
#include <sys/prctl.h>
#include <unistd.h>

void* execute(void* address) {
    void* ret = 0;
    handler_setup_signals();
    asm volatile (
    #ifdef __aarch64__
        "blr %1\n"
        : "=r"(ret)
        : "r"(address)
        : "memory", "x24", "x25", "x26", "x28", "x30"
    #else
        "call *%1\n"
        : "=r"(ret)
        : "r"(address)
        : "memory"
    #endif
    );
    return ret;
}
__thread int unique_tls_inited = 0;
void execute_from_context(aarch64_sigcontext* sc, void* address) {
    int delete_tls = 0;
    size_t ret = 0;
    if (!unique_tls_inited) {
        unique_tls_inited = 1;
        delete_tls = 1;
    }
    asm volatile (
    #ifdef __aarch64__
        "mov x0, %1\n"
        "mov x1, %2\n"
        "mov x2, %3\n"
        "mov x3, %4\n"
        "mov x4, %5\n"
        "mov x5, %6\n"
        "mov x23, sp\n"
        "mov sp, %7\n"
        "stp x6, x7, [sp, #-16]!\n"
        "mov x17, %8\n"
        "blr %9\n"
        "ldp x6, x7, [sp], #16\n"
        "mov sp, x23\n"
        "mov %0, x8\n"
        : "=r"(ret)
        : "r"(sc->regs[0]), "r"(sc->regs[1]), 
          "r"(sc->regs[2]), "r"(sc->regs[3]), 
          "r"(sc->regs[4]), "r"(sc->regs[5]),
          "r"(sc->sp), "r"(tls_init_unique()), "r"(address)
        : "memory",
        // args 1..8
        "x0", "x1", "x2", "x3", "x4", "x5", "x6", "x7",
        // sp, lr, stack saves
        "x23", "x24", "x25", "x26",
        // tls, tsp
        "x17", "x28", "x30"
    #else
        ""
    #endif
    );
    if (delete_tls) tls_fini_unique();
    sc->regs[0] = ret;
    sc->pc = (uint32_t*)sc->regs[30];
}
void launch(void* address) {
    struct sigaction sa_ignore = {0};
    struct sigaction sa_old_int, sa_old_quit;
    sa_ignore.sa_handler = SIG_IGN;
    sigemptyset(&sa_ignore.sa_mask);

    sigaction(SIGINT, &sa_ignore, &sa_old_int);
    sigaction(SIGQUIT, &sa_ignore, &sa_old_quit);

    pid_t pid = fork();
    if (pid == 0) {
        handler_setup_signals();
        set_program_name();
        logger_deb("Jump to entry");
        void* stack = stack_get_top();
        asm volatile (
        #ifdef __aarch64__
            "mov x2, #0\n"
            "mov sp, %0\n"
            "br %1\n"
            : : "r" (stack), "r"(address)
            : "x2", "memory"
        #else // only for debugging
            "xor %%rdx, %%rdx\n"
            "mov %0, %%rsp\n"
            "jmp *%1\n"
            : : "r" (stack), "r"(address)
            : "rdx", "memory"
        #endif
        ); __builtin_unreachable();
    } else if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);
        if (WIFEXITED(status))
            logger_deb("Success exit with code: %i", WEXITSTATUS(status));
        else {
            logger_err("Something goes wrong");
            logger_fatal();
        }
    } else {
        logger_err("Cannot launch entry");
        logger_fatal();
    }
}
void set_program_name(void) {
    int len;
    char* argv = stack_get_argv_len(&len);
    prctl(PR_SET_NAME, get_filename(argv), 0, 0, 0);
    set_proc_self_exe(argv);

    size_t start = (size_t)argv;
    size_t end = start + len;

    if (prctl(PR_SET_MM, PR_SET_MM_ARG_START, start, 0, 0) < 0
        || prctl(PR_SET_MM, PR_SET_MM_ARG_END, end, 0, 0) < 0) {
        logger_warn("To change program name try \"sudo setcap cap_sys_resource+ep shatter\"");
    }
}