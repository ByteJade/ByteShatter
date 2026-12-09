#include "logger.h"
#include <stdlib.h>

static level_t log_level = ERROR;
static const char* prefixes[] = {
    RED_COLOR"[ERROR] ",
    YELLOW_COLOR"[WARNING] ",
    BLUE_COLOR"[DEBUG] ",
    GRAY_COLOR"[LOG] ",
};

void logger_set_level(const char* s_level) {
    switch (*s_level) {
        case 'e': log_level = ERROR; break;
        case 'w': log_level = WARNING; break;
        case 'd': log_level = DEBUG; break;
        case 'l': log_level = LOG; break;
        default: logger_err("logger: unknown logger_log level");
    }
}
level_t logger_get_level(void) {
    return log_level;
}

void logger_lprintf(level_t level, const char* format, ...) {
    if (level > log_level) return;
    
    char buf[256];
    va_list args;
    va_start(args, format);
    vsnprintf(buf, sizeof(buf), format, args);
    va_end(args);
    
    printf("%s %s" RESET_COLOR "\n", prefixes[level], buf);
}
void logger_fatal(void) {
    printf(RED_COLOR "[FATAL] exiting\n" RESET_COLOR);
    exit(EXIT_FAILURE);
}