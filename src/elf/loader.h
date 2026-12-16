#ifndef LOADER_H
#define LOADER_H

#include <elf.h>
#include <stdlib.h>

typedef struct {
    uint8_t* src;
    uint8_t* dst;
    const char* name;
} Plt;

typedef struct {
    Elf64_Ehdr head;
    Elf64_Phdr* pheads;
    struct _Cache* cache;
    size_t dyntag[DT_NUM];

    Elf64_Sym* dynsym;
    uint32_t* sym_cache;
    size_t dynsymsz;
    char* symtab;

    Plt* functions;
    uint8_t* plt;
    size_t pltsz;
    
    uint8_t* base;
    size_t size;
    size_t tls_id;
} Elf;

/* Initializes the guest elf */
Elf* elf_init(const char* filepath);
/* Destroys the guest elf and call fini */
void  elf_fini(Elf* elf);

/* Apply all relocations and call init */
void elf_load(Elf* elf);

/* Fill dyntag table from dyn */
void elf_tag_fill(size_t* dyntag, Elf64_Dyn* dyn);
/* Get value from table and normalize it by base */
size_t elf_tag_get(size_t* dyntag, int val, uint8_t* base);

#endif