#include "tools/logger.h"
#include "handler/launcher.h"
#include "handler/debugger.h"
#include "handler/handler.h"
#include "elf/manager.h"
#include "elf/stack.h"

static int start_stack = STACK_SIZE;

[[noreturn]] void usage(void) {
    printf("Usage:\n");
    printf("\t-debugger : initialize debugger\n");
    printf("\t-preload <path> : load library by path or name\n");
    printf("\t-logger <level> : set logger level\n");
    printf("\t-stack <scale> : set stack size as 1MB * scale\n");
    exit(EXIT_SUCCESS);
}

int parce_argv(int argc, char** argv) {
    int argp = 1;
    for (; argp < argc; argp++) {
        char* arg = argv[argp];
        if (*arg != '-') return argp;
        switch (*(arg+1)) {
            case 'd':
                debugger_init();
                break;
            case 'p':
                manager_dlopen(argv[++argp], RTLD_NOW | RTLD_GLOBAL);
                break;
            case 'l':
                logger_set_level(argv[++argp]);
                break;
            case 's':
                start_stack *= strtoll(argv[++argp], NULL, 0);
                break;
            default: {
                logger_err("Unknown argument: %s ", arg);
                usage();
            }
        }
    }
    logger_err("Wait: filename");
    usage();
}

int main(int argc, char** argv, char** envp) {
    manager_init();
    stack_init(start_stack);
    int guest_argc = parce_argv(argc, argv);

    const char* filename = argv[guest_argc];
    stack_setup(argc - guest_argc, argv + guest_argc, envp);

    setup_signals();
    Library* file = manager_dlopen(filename, RTLD_NOW);
    if (!file) { logger_fatal(); }
    Elf* elf = (Elf*)file->handler;
    launch(elf->base + elf->head.e_entry);

    stack_fini();
    manager_fini();
    debugger_fini();
    return EXIT_SUCCESS;
}