#include "tools.h"
#include <sys/stat.h>
#include <unistd.h>

size_t align_up(size_t address, size_t align) {
    return (address + align - 1) & ~(align - 1);
}
size_t align_down(size_t address, size_t align) {
    return address & ~(align - 1);
}

int get_symlink(const char *filepath, char *dst, size_t size) {
    struct stat st;
    if (lstat(filepath, &st) == -1 || !S_ISLNK(st.st_mode))
        return 0;

    ssize_t len = readlink(filepath, dst, size - 1);
    if (len == -1) return 0;

    dst[len] = '\0';
    return 1;
}
const char* get_filename(const char* filepath) {
    if (!filepath) return NULL;
    const char* slash = strrchr((char*)filepath, '/');
    const char* name = slash ? slash + 1 : filepath;
    return memcmp(name, "my_", 3) ? name : name + 3;
}
uint32_t get_hash(const char* str) {
    char c;
    uint32_t hash = C_HASH;
    while ((c = *str++)) hash += (hash << 5) + c;
    return hash;
}

uint8_t* normalize_address(size_t address, uint8_t* base) {
    return (uint8_t*)address < base ? base + address : (uint8_t*)address;
}