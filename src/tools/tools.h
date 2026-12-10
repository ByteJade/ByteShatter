#ifndef TOOLS_H
#define TOOLS_H

#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <elf.h>

#define C_HASH    5381
#define PAGE_SIZE 4096

size_t align_up(size_t address, size_t align);
size_t align_down(size_t address, size_t align);

int get_symlink(const char *filepath, char *dst, size_t size);
const char* get_filename(const char* filepath);
uint32_t get_hash(const char* str);

uint8_t* normalize_address(size_t address, uint8_t* base);

#endif