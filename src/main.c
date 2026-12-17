#include "tools/logger.h"
#include "handler/launcher.h"
#include "handler/debugger.h"
#include "elf/manager.h"
#include "elf/stack.h"
#include "tools/tools.h"

static int start_stack = STACK_SIZE;

[[noreturn]] void usage(void) {
    printf("Usage: shatter <args> \"file\" <file_args>\n");
    printf("\t--debugger       : initialize debugger\n");
    printf("\t--compatibility  : enable lazy binding and disable unstable code\n");
    printf("\t--preload <path> : load library by path or name\n");
    printf("\t--logger <level> : set logger level\n");
    printf("\t--stack <scale>  : set stack size as 1MB * scale\n");
    exit(EXIT_SUCCESS);
}

int parce_argv(int argc, char** argv) {
    int argp = 1;
    for (; argp < argc; argp++) {
        char* arg = argv[argp];
        if (*arg != '-') return argp;
        char com = *(arg+1);
        if (com == '-') com = *(arg+2);
        switch (com) {
            case 'd':
                debugger_init();
                break;
            case 'c':
                manager_lazy_binding();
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
    int guest_argc = parce_argv(argc, argv);
    Stack* stack = stack_init(start_stack);
    stack_setup(stack, argc - guest_argc, argv + guest_argc, envp);
    handler_init();
    launcher_init();

    Library* file = manager_dlopen(argv[guest_argc], RTLD_NOW);
    if (!file) logger_fatal();
    Elf* elf = (Elf*)file->handler;
    launch(stack, normalize_address(elf->head.e_entry, elf->base));

    stack_fini(stack);
    manager_fini();
    launcher_fini();
    debugger_fini();
    return EXIT_SUCCESS;
}