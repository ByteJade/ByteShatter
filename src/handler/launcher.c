#include "launcher.h"
#include "../handler/handler.h"
#include "../handler/debugger.h"
#include "../tools/logger.h"
#include "../tools/tools.h"
#include "../elf/overrides.h"
#include "../elf/stack.h"
#include <sys/wait.h>
#include <sys/prctl.h>
#include <unistd.h>

void* execute(void* address) {
    void* ret = 0;
    setup_signals();
    asm volatile (
    #ifdef __aarch64__
        "blr %1\n"
        : "=r"(ret)
        : "r"(address)
        : "memory", "x30"
    #else
        "call *%1\n"
        : "=r"(ret)
        : "r"(address)
        : "memory"
    #endif
    );
    return ret;
}
void fini() {
    logger_log("this is finish");

}
void launch(void* address) {
    struct sigaction sa_ignore = {0};
    struct sigaction sa_old_int, sa_old_quit;
    sa_ignore.sa_handler = SIG_IGN;
    sigemptyset(&sa_ignore.sa_mask);

    sigaction(SIGINT, &sa_ignore, &sa_old_int);
    sigaction(SIGQUIT, &sa_ignore, &sa_old_quit);

    pid_t pid = debugger_enabled() ? 0 : fork();
    if (pid == 0) {
        setup_signals();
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