#include <dlfcn.h>
#include <stdio.h>

const char* native_name = "libc.so.6";
const char* guest_name = "./lib.so";
const char* native_symbol = "printf";
const char* guest_symbol = "foo";

int main() {
    void* native = dlopen(guest_name, RTLD_NOW);
    if (!native) {
        printf("cannot open %s: %s\n", native_name, dlerror());
        return 1;
    }
    void* guest = dlopen(guest_name, RTLD_NOW);
    if (!guest) {
        printf("cannot open %s: %s\n", guest_name, dlerror());
        return 1;
    }
    int(*n_printf)(const char*, int) = dlsym(native, native_symbol);
    if (!n_printf) {
        printf("cannot find %s: %s\n", native_symbol, dlerror());
        return 1;
    }
    int(*g_foo)(const char*) = dlsym(guest, guest_symbol);
    if (!g_foo) {
        printf("cannot find %s: %s\n", guest_symbol, dlerror());
        return 1;
    }
    printf("count: %i\n", n_printf("foo: %i\n", g_foo("main")));
    return 0;
}