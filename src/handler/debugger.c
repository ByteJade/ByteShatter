#include "debugger.h"
#include "handler.h"
#include "../tools/logger.h"
#include "../compiler/cache.h"
#include "../elf/manager.h"
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int enabled = 0;
static int patch = -1;
static pthread_mutex_t mut;
static int singlestep = 0;

void debugger_init(void) {
    enabled = 1;
    singlestep = 1;
}
void debugger_fini(void) {
    enabled = 0;
}
void print_memory(aarch64_sigcontext* sc, char argv[3][64], int argc) {
    size_t reg = sc_get_reg_host(sc, argv[1]+1);
    if (!reg) {
        logger_err("%s = (NULL)", argv[1]);
        return;
    }
    char* sep = strpbrk(argv[1], "+-");
    if (sep) reg += strtol(sep, NULL, 0);
    if (argc == 3) {
        uint64_t write_d = strtol(argv[2], NULL, 0);
        switch (*argv[0]) {
            case 'b': *(uint8_t*)(reg) = write_d; break;
            case 'h': *(uint16_t*)(reg) = write_d; break;
            case 'w': *(uint32_t*)(reg) = write_d; break;
            case 'd': *(uint64_t*)(reg) = write_d; break;
        }
    } else {
        switch (*argv[0]) {
            case 'b': printf("%s: %x\n", argv[1], *(uint8_t*)(reg)); break;
            case 'h': printf("%s: %x\n", argv[1], *(uint16_t*)(reg)); break;
            case 'w': printf("%s: %x\n", argv[1], *(uint32_t*)(reg)); break;
            case 'd': printf("%s: %lx\n", argv[1], *(uint64_t*)(reg)); break;
        }
    }
}
void debugger_help() {
    printf("debugger commands:\n");;
    printf("skip - go to next compiled function\n");
    printf("exit - continue execution\n");
    printf("quit - exit from programm\n");
    printf("flags - print cpu flags\n");
    printf("regs - print cpu regs\n");
    printf("(b,h,w,d) [<reg>+<imm>] - print data in this location\n");
    printf("(b,h,w,d) [<reg>+<imm>] <data> - write data to this location\n");
    printf("level <log_level> - set log level (log, deb, warn, err)\n");
    printf("patch <id> - stop at this patch\n");
    printf("cache - print last compiled block\n");
    printf("usage - print memory usage\n");
}
void debugger_step(aarch64_sigcontext* sc) {
    if (!enabled) return;
    pthread_mutex_lock(&mut);
    Cache* cache = NULL;
    Elf* elf = manager_dl_find_object((uint8_t*)sc->pc, 1);
    if (!elf) elf = manager_dl_find_object((uint8_t*)sc->pc, 0);
    if (elf) {
        cache = elf->cache;
    } else logger_warn("debugger not in elf");
    int run = 1;
    char line[256];
    char argv[3][64];
    int argc;
    while (run) {
        printf("> ");
        if (!fgets(line, sizeof(line), stdin)) break;
        argc = sscanf(line, "%s %s %s", argv[0], argv[1], argv[2]);
        if (!argc) break;
        switch (*argv[0]) {
            case 's':
                singlestep = 1;
                [[fallthrough]];
            case 'e':
                run = 0;
                break;
            case 'q':
                exit(EXIT_FAILURE);
                break;
            case 'f':
                sc_print_flags(sc);
                break;
            case 'r':
                sc_print_regs_host(sc);
                break;
            case 'p':
                if (argc < 2) break;
                patch = atoi(argv[1]);
                break;
            case 'b': case 'h':
            case 'w': case 'd':
                if (argc < 2) break;
                print_memory(sc, argv, argc);
                break;
            case 'l':
                if (argc < 2) break;
                logger_set_level(argv[1]);
                break;
            case 'c':
                cache_print(cache);
                break;
            case 'u':
                printf("Cache usage: %li bytes\n", cache_usage(cache));
                break;
            default:
                debugger_help();
        }
    }
    pthread_mutex_unlock(&mut);
}
int debugger_enabled(void) {
    return enabled;
}
uint32_t debugger_patch(void) {
    return patch;
}
int debugger_singlestep(void) {
    int ret = singlestep;
    singlestep = 0;
    return ret;
}