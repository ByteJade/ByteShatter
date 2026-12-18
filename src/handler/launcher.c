#include "launcher.h"
#include "handler.h"
#include "../tools/logger.h"
#include "../tools/vector.h"
#include "../tools/tools.h"
#include "../elf/overrides.h"
#include "../elf/tls.h"
#include <stdlib.h>
#include <sys/wait.h>
#include <sys/prctl.h>
#include <unistd.h>

Buffer** stack_frames = NULL;

void init_stack_frame(Buffer** stack, uint32_t* start) {
    Buffer* frame = (Buffer*)malloc(sizeof(Buffer));
    logger_assert(frame == NULL);
    frame->data[0] = (size_t)start;
    frame->data[1] = (size_t)tls_init_unique(&frame->tls_inited);
    *stack = frame;
}
size_t* get_stack_frame(uint32_t* start) {
    int end = vector_size(stack_frames);
    for (int i = 0; i < end; i++) {
        if (stack_frames[i] == NULL) {
            init_stack_frame(stack_frames + i, start);
            return &stack_frames[i]->data[BUFS];
        }
    }
    int new_frame = vector_push(vector_p(stack_frames));
    init_stack_frame(stack_frames + new_frame, start);
    return &stack_frames[new_frame]->data[BUFS];
}
void free_stack_frame(size_t* stack) {
    int end = vector_size(stack_frames);
    for (int i = 0; i < end; i++) {
        Buffer* frame = stack_frames[i];
        if (&frame->data[BUFS] == stack) {
            if (frame->tls_inited)
                tls_fini_unique();
            stack_frames[i] = NULL;
            free(frame);
        }
    }
}

void launcher_init(void) {
    stack_frames = (Buffer**)vector_init(sizeof(Buffer*), CAP_MIN);
}
void launcher_fini(void) {
    int end = vector_size(stack_frames);
    for (int i = 0; i < end; i++) {
        Buffer* frame = stack_frames[i];
        if (frame) free(frame);
    }
    vector_fini(stack_frames);
}

void trampoline(void) {
#ifdef __aarch64__
    __asm__ __volatile__ (
        // save used registers
        "stp x28, x30, [x18, #-16]!\n"
        "stp x22, x23, [x18, #-16]!\n"
        "stp x24, x25, [x18, #-16]!\n"
        "stp x26, x27, [x18, #-16]!\n"
        // save trampoline buffer
        "mov x22, x18\n"
        // load target, tls
        "ldp x26, x27, [x18, #-16]!\n"

        // set tsp
        "mov x28, sp\n"
        // call target
        "blr x26\n"
        // load sp
        "mov sp, x28\n"

        // load trampoline buffer
        "mov x18, x22\n"
        "ldp x26, x27, [x18], #16\n"
        "ldp x24, x25, [x18], #16\n"
        "ldp x22, x23, [x18], #16\n"
        "ldp x28, x30, [x18], #16\n"

        // 0 arg
        "mov x0, x18\n"
        // delete buffer
        "stp x8, x30, [sp, #-16]!\n"
        "bl free_stack_frame\n"
        "ldp x8, x30, [sp], #16\n"

        // return rax
        "mov x0, x8\n"
        : : :
    );
#endif
}
void launch(Stack* stack, void* address) {
    struct sigaction sa_ignore = {0};
    sa_ignore.sa_handler = SIG_IGN;
    sigemptyset(&sa_ignore.sa_mask);

    sigaction(SIGINT, &sa_ignore, NULL);
    sigaction(SIGQUIT, &sa_ignore, NULL);

    pid_t pid = fork();
    if (pid == 0) {
        handler_setup_signals();
        set_program_name(stack);
        logger_deb("Jump to entry %p", address);
        void* top = stack_get_top(stack);
        __asm__ __volatile__ (
        #ifdef __aarch64__
            "mov x2, #0\n"
            "mov sp, %0\n"
            "br %1\n"
            : : "r" (top), "r"(address)
            : "x2", "memory"
        #else // only for debugging
            "xor %%rdx, %%rdx\n"
            "mov %0, %%rsp\n"
            "jmp *%1\n"
            : : "r" (top), "r"(address)
            : "rdx", "memory"
        #endif
        ); __builtin_unreachable();
    } else if (pid > 0) {
        int status;
        waitpid(pid, &status, 0);
        if (WIFEXITED(status)) {
            logger_deb("Success exit with code: %i", WEXITSTATUS(status));
            if (WEXITSTATUS(status) == EXIT_FAILURE) {
                logger_warn("EXIT_FAILURE");
                exit(EXIT_FAILURE);
            }
        } else {
            logger_err("Something goes wrong");
            logger_fatal();
        }
    } else {
        logger_err("Cannot launch entry");
        logger_fatal();
    }
}
void set_program_name(Stack* stack) {
    int len;
    char* argv = stack_get_argv_len(stack, &len);
    prctl(PR_SET_NAME, get_filename(argv), 0, 0, 0);
    set_proc_self_exe(argv);

    size_t start = (size_t)argv;
    size_t end = start + len;

    if (prctl(PR_SET_MM, PR_SET_MM_ARG_START, start, 0, 0) < 0
        || prctl(PR_SET_MM, PR_SET_MM_ARG_END, end, 0, 0) < 0) {
        logger_warn("To change program name try \"sudo setcap cap_sys_resource+ep shatter\"");
    }
}