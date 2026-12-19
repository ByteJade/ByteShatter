#define _GNU_SOURCE
#include "manager.h"
#include "overrides.h"
#include "../compiler/cache.h"
#include "../tools/tools.h"
#include "../tools/vector.h"
#include "../tools/logger.h"
#include <link.h>
#include <string.h>
#include <sys/mman.h>

#define PREF_C 3
static const char* prefixes[PREF_C] = {
    "./lib/",
    "/lib/",
    "",
};
static const char* my_prefixes[PREF_C] = {
    "./lib/my_",
    "../lib/my_",
    "my_",
};
#define NORET_C 6
static const char* noret[NORET_C] = {
    "exit",
    "abort",
    "_exit",
    "_Unwind_Resume",
    "__stack_chk_fail",
    "__assert_fail",
};

typedef struct {
    const char* symname;
    Elf64_Addr patch;
} Search_data;

static Library** libraries = NULL;
static const char* error = NULL;
static int lazy_binding = 0;

static int _manager_patch_library(struct dl_phdr_info* info, size_t size, void* data) {
    (void)size;
    uint8_t* base = (uint8_t*)info->dlpi_addr;
    Elf64_Dyn* dyn = NULL;
    for (int i = 0; i < info->dlpi_phnum; i++) {
        const Elf64_Phdr* phdr = info->dlpi_phdr + i;
        if (phdr->p_type == PT_DYNAMIC) {
            dyn = (Elf64_Dyn*)(base + phdr->p_vaddr);
            break;
        }
    }

    if (!dyn) return 0;
    size_t dyntag[DT_NUM];
    elf_tag_fill(dyntag, dyn);
    const char* strtab = (const char*)elf_tag_get(dyntag, DT_STRTAB, base);
    Elf64_Sym* symtab = (Elf64_Sym*)elf_tag_get(dyntag, DT_SYMTAB, base);
    Elf64_Rela *rela = (Elf64_Rela*)elf_tag_get(dyntag, DT_RELA, base);
    size_t rela_size = elf_tag_get(dyntag, DT_RELASZ, NULL);
    if (!(strtab && symtab && rela)) return 0;

    Search_data* search = (Search_data*)data;
    size_t count = rela_size / sizeof(Elf64_Rela);
    for (size_t i = 0; i < count; i++) {
        Elf64_Rela cur = rela[i];
        uint32_t idx = ELF64_R_SYM(cur.r_info);
        uint32_t type = ELF64_R_TYPE(cur.r_info);
        Elf64_Addr* patch = (Elf64_Addr*)(base + cur.r_offset);
        if (type == R_X86_64_JUMP_SLOT || type == R_X86_64_GLOB_DAT) {
            const char* name = strtab + symtab[idx].st_name;
            if (strcmp(name, search->symname) == 0) {
                logger_log("Success patch %s in %s", name, info->dlpi_name);
                void* page_start = (void*)align_down((size_t)patch, PAGE_SIZE);
                mprotect(page_start, PAGE_SIZE, PROT_READ | PROT_WRITE | PROT_EXEC);
                *patch = (Elf64_Addr)search->patch;
            }
        }
    }
    return 0;
}
void* _manager_guest_fastcache(Elf* elf, uint8_t* symbol) {
    Cache* cache = elf->cache;
    cache_lock(cache);
    uint32_t block_id = cache_search(cache, symbol);
    uint32_t* dst = cache_compile(cache, block_id);
    cache_unlock(cache);
    return dst;
}
void* _manager_get_sym(Library* lib, const char* symname) {
    void* override = overrides_dlsym(symname);
    if (override) return override;
    if (lib->type == WRAPPER) {
        char tmp[256];
        strcpy(tmp, "my_");
        strcat(tmp, symname);
        return dlsym(lib->handler, tmp);
    } else if (lib->type == GUEST) {
        Elf* elf = (Elf*)lib->handler;
        char* symtab_str = (char*)elf_tag_get(elf->dyntag, DT_STRTAB, elf->base); 
        uint32_t hash = get_hash(symname);
        for (size_t j = 1; j < elf->dynsymsz; j++) {
            Elf64_Sym* sym = &elf->dynsym[j];
            if (sym->st_shndx != SHN_UNDEF && elf->sym_cache[j] == hash) {
                const char* sym_name = symtab_str + sym->st_name;
                if (strcmp(sym_name, symname) == 0) {
                    logger_deb("Found %s in %s", symname, lib->name);
                    uint8_t* symbol = normalize_address(sym->st_value, elf->base);
                    if (!manager_is_lazy_binding() && ELF64_ST_TYPE(sym->st_info) == STT_FUNC)
                        return _manager_guest_fastcache(elf, symbol);
                    return symbol;
                }
            }
        }
    }
    error = "No such symbol";
    return NULL;
}
void _manager_finish_fullpath(char* fullpath, const char* filepath, const char* prefix) {
    strcpy(fullpath, prefix);
    strcat(fullpath, filepath);
    char link[256];
    if (get_symlink(fullpath, link, sizeof(link))) {
        logger_log("%s is link to %s", filepath, link);
        const char* name = get_filename(filepath);
        strcpy((char*)name, link);
    }
}
void* _manager_try_dlopen(const char* filepath, FileType* type) {
    char fullpath[256];
    void* handler = NULL;
    const char* name = get_filename(filepath);
    const char** prefix;
    if (name[0] == 'm' && name[1] == 'y') {
        prefix = prefixes;
    } else prefix = my_prefixes;
    for (int i = 0; i < PREF_C; i++) {
        _manager_finish_fullpath(fullpath, name, prefix[i]);
        handler = dlopen(fullpath, RTLD_NOW | RTLD_GLOBAL);
        if (handler) {
            logger_deb("Open wrapper file: %s", fullpath);
            *type = WRAPPER;
            return handler;
        }
    }
    for (int i = 0; i < PREF_C; i++) {
        _manager_finish_fullpath(fullpath, filepath, prefixes[i]);
        handler = elf_init(fullpath);
        if (handler) {
            logger_deb("Open guest file: %s", fullpath);
            *type = GUEST;
            break;
        }
        handler = dlopen(fullpath, RTLD_NOW | RTLD_GLOBAL);
        if (handler) {
            logger_warn("Open native file: %s", fullpath);
            *type = NATIVE;
            break;
        }
    }
    return handler;
}
void manager_lazy_binding(void) {
    lazy_binding = 1;
}
int manager_is_lazy_binding(void) {
    return lazy_binding;
}

void manager_init(void) {
    tls_init();
    libraries = (Library**)vector_init(sizeof(Library*), CAP_MIN);
}
void manager_fini(void) {
    int end = vector_size(libraries);
    for (int i = 0; i < end; i++) {
        manager_dlclose(libraries[i]);
    }
    vector_fini(libraries);
    tls_fini();
}

Library* manager_dlopen(const char* filepath, int flags) {
    (void) flags;
    Library* lib;
    const char* name = get_filename(filepath);
    int end = vector_size(libraries);
    for (int i = 0; i < end; i++) {
        lib = libraries[i];
        if (lib && strcmp(name, lib->name) == 0) {
            lib->refs++;
            return lib;
        }
    }
    FileType type;
    void* handler = _manager_try_dlopen(filepath, &type);
    if (handler) {
        lib = (Library*)malloc(sizeof(Library));
        logger_assert(lib == NULL);
        lib->type = type;
        lib->name = strdup(name);
        lib->refs = 1;
        lib->handler = handler;
        size_t cur = vector_push(vector_p(libraries));
        libraries[cur] = lib;
        if (type == GUEST) {
            elf_load((Elf*)handler);
        }
    } else {
        lib = NULL;
        error = "No correct file";
        logger_err("Elf_manager: Cannot open file: %s", name);
    }
    return lib;
}
void manager_dlclose(Library* lib) {
    int end = vector_size(libraries);
    if (--lib->refs > 0) return;
    for (int i = 0; i < end; i++) {
        if (libraries[i] == lib) {
            if (lib->type == GUEST)
                elf_fini((Elf*)lib->handler);
            else dlclose(lib->handler);
            free((void*)lib->name);
            free(lib);
            libraries[i] = NULL;
            return;
        }
    }
}

int manager_is_noret(const char* name) {
    if (!name) return 0;
    for (int i = 0; i < NORET_C; i++) {
        if (strcmp(name, noret[i]) == 0) {
            return 1;
        }
    }
    return 0;
}
const char* manager_dl_get_plt(uint8_t* address) {
    Elf* elf = manager_dl_find_object(address, 0);
    int end = vector_size(elf->functions);
    for (int i = 0; i < end; i++) {
        if (elf->functions[i].src == address) {
            return elf->functions[i].name;
        }
    }
    return NULL;
}
Elf* manager_dl_find_object(uint8_t* address, int host) {
    int end = vector_size(libraries);
    for (int i = 0; i < end; i++) {
        Library* lib = libraries[i];
        if (lib && lib->type == GUEST) {
            Elf* elf = (Elf*)lib->handler;
            uint8_t* base_start = elf->base;
            uint8_t* base_end = base_start + elf->size;
            if (host) {
                base_start += elf->size;
                base_end += elf->size;
            }
            if (address >= base_start && address < base_end)
                return elf;
        }
    }
    return NULL;
}
uint8_t* manager_dlsym(Library* lib, const char* symname) {
    if (lib != RTLD_DEFAULT && lib != RTLD_NEXT) {
        uint8_t* addr = _manager_get_sym(lib, symname);
        if (addr) return addr;
    } else {
        size_t end = vector_size(libraries);
        for (size_t i = 0; i < end; i++) {
            if (libraries[i]) {
                void* sym = _manager_get_sym(libraries[i], symname);
                if (sym) {
                    if (lib == RTLD_NEXT) lib = (Library*)RTLD_DEFAULT;
                    else return (uint8_t*)sym;
                }
            }
        }
    }
    void* sym = dlsym(RTLD_DEFAULT, symname);
    if (sym) {
        logger_warn("Using native symbol: %s", symname);
        return sym;
    }
    return NULL;
}
uint8_t* manager_dlsym_noself(Elf* elf, const char* symname) {
    size_t end = vector_size(libraries);
    Library* self = NULL;
    for (size_t i = 0; i < end; i++) {
        Library* lib = libraries[i];
        if (lib) {
            if (lib->handler == elf) self = lib;
            else {
                void* sym = _manager_get_sym(lib, symname);
                if (sym) return (uint8_t*)sym;
            }
        }
    } // No symbol, try self
    return self ? manager_dlsym(self, symname) : NULL;
}

const char* manager_dlerror(void) {
    const char* ret = error ? error : dlerror();
    error = NULL;
    return ret;
}
void manager_dloverride(const char* symname, size_t target) {
    Search_data data = {symname, target};
    dl_iterate_phdr(_manager_patch_library, &data);
}
