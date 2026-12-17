#include "loader.h"
#include "manager.h"
#include "tls.h"
#include "../compiler/cache.h"
#include "../tools/tools.h"
#include "../tools/logger.h"
#include "../tools/vector.h"
#include <stdint.h>

void _elf_mmap_base(Elf* elf) {
    uint8_t* base = NULL;
    size_t max = 0;
    size_t min = SIZE_MAX;
    for (int i = 0; i < elf->head.e_phnum; i++) {
        Elf64_Phdr* phdr = elf->pheads + i;
        if (phdr->p_type == PT_LOAD) {
            size_t start = phdr->p_vaddr;
            size_t end = start + phdr->p_memsz;
            if (start < min) min = start;
            if (end > max) max = end;
        }
    }
    if (elf->head.e_type == ET_EXEC){
        logger_warn("Non-PIE file");
        base = (uint8_t*)min;
    }
    min = align_down(min, PAGE_SIZE);
    max = align_up(max, PAGE_SIZE);
    size_t size = max - min;
    elf->cache = cache_init(&elf->base, base, size);
    elf->size = size;
}
void _elf_reloc_relr(Elf* elf, Elf64_Relr* relr, int relrsz) {
    size_t count = relrsz / sizeof(Elf64_Addr);
    Elf64_Addr *where = NULL;
    Elf64_Addr base = (Elf64_Addr)elf->base;
    for (size_t i = 0; i < count; i++) {
        Elf64_Addr entry = relr[i];
        if (!(entry & 1)) {
            where = (Elf64_Addr*)(base + entry);
            *where++ += base;
        } else {
            for (long i = 0; (entry >>= 1) != 0; i++) {
                if (entry&1) where[i] += base;
            } where += 63;
        }
    }
}
void _elf_reloc_rela(Elf* elf, Elf64_Rela* rela, int relasz) {
    int allright = 1;
    Elf64_Sym* symtab = (Elf64_Sym*)elf_tag_get(elf->dyntag, DT_SYMTAB, elf->base);
    char* strtab = (char*)elf_tag_get(elf->dyntag, DT_STRTAB, elf->base);
    for (size_t i = 0; i < relasz / sizeof(Elf64_Rela); i++) {
        Elf64_Rela* rel = rela + i;
        Elf64_Addr* patch = (Elf64_Addr*)normalize_address(rel->r_offset, elf->base);
        Elf64_Sym* sym = symtab + ELF64_R_SYM(rel->r_info);
        const char* symname = strtab + sym->st_name;
        switch(ELF64_R_TYPE(rel->r_info)) {
            case R_X86_64_JUMP_SLOT:
            case R_X86_64_GLOB_DAT: {
                size_t end = vector_size(elf->functions);
                for (size_t i = 0; i < end; i++) {
                    if (elf->functions[i].dst == (uint8_t*)patch) {
                        elf->functions[i].name = symname;
                        break;
                    }
                }
            } break;
        }
    }
    for (size_t i = 0; i < relasz / sizeof(Elf64_Rela); i++) {
        Elf64_Rela* rel = rela + i;
        Elf64_Addr* patch = (Elf64_Addr*)normalize_address(rel->r_offset, elf->base);
        Elf64_Sym* sym = symtab + ELF64_R_SYM(rel->r_info);
        const char* symname = strtab + sym->st_name;
        switch(ELF64_R_TYPE(rel->r_info)) {
            case R_X86_64_NONE: break;
            case R_X86_64_64:
                *patch = (size_t)elf->base + sym->st_value + rel->r_addend;
                break;
            case R_X86_64_RELATIVE:
                *patch = (Elf64_Addr)normalize_address(rel->r_addend, elf->base);
                break;
            case R_X86_64_DTPMOD64:
                *patch = elf->tls_id;
                break;
            case R_X86_64_DTPOFF64:
                *patch = sym->st_value + rel->r_addend;
                break;
            case R_X86_64_TPOFF64:
                *patch = sym->st_value + rel->r_addend + tls_get_segment_offset(elf->tls_id);
                break;
            case R_X86_64_IRELATIVE: {
                Elf64_Addr (*irel)() = (Elf64_Addr(*)())normalize_address(rel->r_addend, elf->base);
                *patch = irel();
            } break;
            case R_X86_64_JUMP_SLOT:
            case R_X86_64_GLOB_DAT: {
                if (ELF64_ST_BIND(sym->st_info) == STB_WEAK) {
                    *patch = 0;
                } else {
                    void* sym_addr = manager_dlsym_noself(elf, symname);
                    if (sym_addr) {
                        *patch = (Elf64_Addr)sym_addr;
                    } else{
                        logger_err("Undefined GLOB symbol: %s", symname);
                        allright = 0;
                    }
                }
            } break;
            case R_X86_64_COPY: {
                void* sym_addr = manager_dlsym_noself(elf, symname);
                size_t size = sym->st_size;
                if (sym_addr && size) {
                    memmove(patch, sym_addr, size);
                    manager_dloverride(symname, (size_t)patch);
                } else {
                    logger_err("Undefined COPY symbol: %s", symname);
                    allright = 0;
                }
            } break;
            default:
                logger_err("Unknown RELA %i", ELF64_R_TYPE(rel->r_info));
                allright = 0;
        }
    }
    if (!allright) logger_fatal();
}
void _elf_search_symbols(Elf* elf, FILE* fp) {
    int shnum = elf->head.e_shnum;
    Elf64_Shdr* sheads = (Elf64_Shdr*)malloc(sizeof(Elf64_Shdr)*shnum);
    logger_assert(sheads == NULL);
    fseek(fp, elf->head.e_shoff, SEEK_SET);
    if (fread(sheads, sizeof(Elf64_Shdr), shnum, fp)) {
        Elf64_Shdr *shstr_hdr = &sheads[elf->head.e_shstrndx];
        char *shstr = malloc(shstr_hdr->sh_size);
        fseek(fp, shstr_hdr->sh_offset, SEEK_SET);
        (void)fread(shstr, 1, shstr_hdr->sh_size, fp);
        for (int i = 0; i < shnum; i++) {
            Elf64_Shdr* shdr = sheads + i;
            if (shdr->sh_type == SHT_DYNSYM) {
                elf->dynsym = (Elf64_Sym*)normalize_address(shdr->sh_addr, elf->base);
                elf->dynsymsz = shdr->sh_size / shdr->sh_entsize;
                Elf64_Shdr* strhdr = sheads + shdr->sh_link;
                elf->symtab = (char*)normalize_address(strhdr->sh_addr, elf->base);
            } else if (strcmp(shstr + shdr->sh_name, ".plt") == 0) {
                elf->plt = normalize_address(shdr->sh_addr, elf->base);
                elf->pltsz = shdr->sh_size;
            }
        }
        if (elf->symtab && elf->dynsym) {
            char* symtab = elf->symtab;
            elf->sym_cache = (uint32_t*)malloc(sizeof(uint32_t) * elf->dynsymsz);
            logger_assert(elf->sym_cache == NULL);
            for (size_t j = 1; j < elf->dynsymsz; j++) {
                Elf64_Sym* sym = elf->dynsym + j;
                const char* sym_name = symtab + sym->st_name;
                elf->sym_cache[j] = get_hash(sym_name);
            }
        } else logger_warn("Elf: Symbols undefined\n");
        free(shstr);
    }
    if (!elf->plt) {
        logger_err("Cannot find plt section");
        logger_fatal();
    } else {
        elf->functions = vector_init(sizeof(Plt), CAP_MIN);
        for (size_t i = 0; i < elf->pltsz; i+=16) {
            uint8_t* src = elf->plt + i;
            #ifdef __aarch64__
            _manager_guest_fastcache(elf, src);
            #endif
            if (src[0] == 0xff && src[1] == 0x25) {
                size_t id = vector_push(vector_p(elf->functions));
                elf->functions[id].src = src;
                elf->functions[id].dst = src+6 + *(uint32_t*)(src+2);
            }
        }
    }
    free(sheads);
}

Elf* elf_init(const char* filepath) {
    FILE* fp = fopen(filepath, "rb");
    if (!fp) return NULL;
    Elf* elf = (Elf*)calloc(1, sizeof(Elf));
    logger_assert(elf == NULL);
    if (fread(&elf->head, 1, sizeof(Elf64_Ehdr), fp) != sizeof(Elf64_Ehdr)
        || memcmp(elf->head.e_ident, ELFMAG, SELFMAG)) {
        fclose(fp);
        elf_fini(elf);
        logger_err("Elf_loader: Bad or corrupted header");
        return NULL;
    }
    elf->pheads = (Elf64_Phdr*)malloc(sizeof(Elf64_Phdr) * elf->head.e_phnum);
    logger_assert(elf->pheads == NULL);
    fseek(fp, elf->head.e_phoff, SEEK_SET);
    (void)fread(elf->pheads, sizeof(Elf64_Phdr), elf->head.e_phnum, fp);
    _elf_mmap_base(elf);
    Elf64_Dyn* dyn = NULL;
    for (int i = 0; i < elf->head.e_phnum; i++) {
        Elf64_Phdr* phdr = elf->pheads + i;
        if (phdr->p_type == PT_LOAD) {
            uint8_t* dst = normalize_address(phdr->p_vaddr, elf->base);
            fseek(fp, phdr->p_offset, SEEK_SET);
            (void)fread(dst, 1, phdr->p_filesz, fp);
            if (phdr->p_filesz != phdr->p_memsz) {
                memset(dst + phdr->p_filesz, 0,
                    phdr->p_memsz - phdr->p_filesz
                );
            }
        } else if (phdr->p_type == PT_TLS) {
            fseek(fp, phdr->p_offset, SEEK_SET);
            elf->tls_id = tls_request_segment(phdr->p_filesz,phdr->p_memsz, phdr->p_align, fp);
            logger_warn("TLS used");
            #ifndef __aarch64__
                logger_fatal();
            #endif
        } else if (phdr->p_type == PT_DYNAMIC) {
            dyn = (Elf64_Dyn*)normalize_address(phdr->p_vaddr, elf->base);
        }
    }
    _elf_search_symbols(elf, fp);
    fclose(fp);
    elf_tag_fill(elf->dyntag, dyn);
    char* strtab = (char*)elf_tag_get(elf->dyntag, DT_STRTAB, elf->base);
    for (; dyn->d_tag != DT_NULL; dyn++) {
        if (dyn->d_tag == DT_NEEDED) {
            const char* name = strtab + dyn->d_un.d_val;
            manager_dlopen(name, RTLD_GLOBAL|RTLD_NOW);
        }
    }
    return elf;
}
void elf_fini(Elf* elf) {
    void (*fini)() = (void(*)())elf_tag_get(elf->dyntag, DT_FINI, elf->base);
    size_t* fini_array = (size_t*)elf_tag_get(elf->dyntag, DT_FINI_ARRAY, elf->base);
    size_t fini_arraysz = elf_tag_get(elf->dyntag, DT_FINI_ARRAYSZ, NULL);
    
    if (fini) {
        logger_log("Jump to fini %p", fini);
        fini();
    }
    if (fini_array) {
        size_t count = fini_arraysz / sizeof(Elf64_Addr);
        for (size_t i = 0; i < count; i++) {
            fini = (void(*)())normalize_address(fini_array[i], elf->base);
            logger_log("Jump to fini_array[%i] %p", i, fini);
            fini();
        }
    }
    if (elf) {
        vector_fini(elf->functions);
        cache_fini(elf->cache);
        free(elf->sym_cache);
        free(elf->pheads);
        free(elf);
    }
}

void elf_load(Elf* elf) {
    Elf64_Relr* relr = (Elf64_Relr*)elf_tag_get(elf->dyntag, DT_RELR, elf->base);
    Elf64_Rela* rela = (Elf64_Rela*)elf_tag_get(elf->dyntag, DT_RELA, elf->base);
    Elf64_Rela* jmprel = (Elf64_Rela*)elf_tag_get(elf->dyntag, DT_JMPREL, elf->base);
    if (relr) _elf_reloc_relr(elf, relr, elf_tag_get(elf->dyntag, DT_RELRSZ, NULL));
    if (rela) _elf_reloc_rela(elf, rela, elf_tag_get(elf->dyntag, DT_RELASZ, NULL));
    if (jmprel) _elf_reloc_rela(elf, jmprel, elf_tag_get(elf->dyntag, DT_PLTRELSZ, NULL));
    void (*init)() = (void(*)())elf_tag_get(elf->dyntag, DT_INIT, elf->base);
    size_t* init_array = (size_t*)elf_tag_get(elf->dyntag, DT_INIT_ARRAY, elf->base);
    size_t init_arraysz = elf_tag_get(elf->dyntag, DT_INIT_ARRAYSZ, NULL);
    if (init) {
        logger_log("Jump to init %p", init);
        init();
    }
    if (init_array) {
        size_t count = init_arraysz / sizeof(Elf64_Addr);
        for (size_t i = 0; i < count; i++) {
            init = (void(*)())normalize_address(init_array[i], elf->base);
            logger_log("Jump to init_array[%i] %p", i, init);
            init();
        }
    }
}

void elf_tag_fill(size_t* dyntag, Elf64_Dyn* dyn) {
    for (int i = 0; i < DT_NUM; i++) dyntag[i] = 0;
    for (; dyn->d_tag != DT_NULL; dyn++) {
        int tag = dyn->d_tag;
        if (tag > DT_NEEDED && tag < DT_NUM) {
            dyntag[tag] = dyn->d_un.d_val;
        }
    }
}
size_t elf_tag_get(size_t* dyntag, int val, uint8_t* base) {
    size_t dat = dyntag[val];
    if (dat && base) dat = (size_t)normalize_address(dat, base);
    return dat;
}