#include "compiler.h"
#include "encoder.h"
#include "cache.h"
#include "../tools/vector.h"
#include "../tools/logger.h"
#include "../elf/manager.h"
#include "../handler/debugger.h"
#include "../printers/printer_x86_64.h"
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

compiler_t* compiler_init(void) {
    compiler_t* compiler = (compiler_t*)malloc(sizeof(compiler_t));
    logger_assert(compiler == NULL);

    compiler->cache = NULL;
    compiler->sizes = (uint8_t*)vector_init(sizeof(uint8_t), CAP_BIG);
    compiler->buffer = (X86_64*)vector_init(sizeof(X86_64), CAP_BIG);
    compiler->blocks = (block_t*)vector_init(sizeof(block_t), CAP_MIN);
    compiler->points = (point_t*)vector_init(sizeof(point_t), CAP_BIG);
    compiler->patches = (patch_t*)vector_init(sizeof(patch_t), CAP_MIN);
    compiler->reader = 0;
    compiler->entry = NULL;
    compiler->start = NULL;
    compiler->flags = 0;

    return compiler;
}
void compiler_fini(compiler_t* compiler) {
    if (compiler) {
        vector_fini(compiler->sizes);
        vector_fini(compiler->buffer);
        vector_fini(compiler->blocks);
        vector_fini(compiler->points);
        vector_fini(compiler->patches);
        free(compiler);
    }
}
void push_jump(compiler_t* compiler, int delta) {
    size_t i = 0;
    uint8_t* dst = compiler->guest + delta;
    point_t* points = compiler->points;
    size_t end = vector_size(points);
    for (; i < end; i++) {
        uint8_t* p = points[i].point;
        if (p == dst) return;
        if (p > dst) break;
    }
    end = vector_push(vector_p(compiler->points));
    points = compiler->points;
    for (size_t y = end; y > i; y--) {
        points[y].point = points[y-1].point;
    }
    points[i].point = dst;
}
point_t* search_point(compiler_t* compiler, uint8_t* guest) {
    point_t* points = compiler->points;
    size_t size = vector_size(points);
    if (!size) return NULL;
    if (guest > points[size-1].point) return NULL;
    size_t left = 0;
    size_t right = size;
    while (left < right) {
        size_t mid = left + (right - left) / 2;
        point_t* p = points + mid;
        if (p->point == guest) return p;
        if (p->point < guest) left = mid + 1;
        else right = mid;
    }
    return NULL;
}
int has_block(compiler_t* compiler, uint8_t* p) {
    size_t end = vector_size(compiler->blocks);
    for (size_t i = 0; i < end; i++) {
        block_t* block = compiler->blocks + i;
        if (p >= block->start && p < block->end) {
            return 1;
        }
    }
    return 0;
}
void block_start(compiler_t* compiler) {
    size_t block_p = vector_push(vector_p(compiler->blocks));
    block_t* block = compiler->blocks + block_p;
    block->start = compiler->guest;
    block->end = 0;
    block->buffer = vector_size(compiler->buffer);
    block->size = 0;
}
int jump(compiler_t* compiler) {
    size_t prev_p = vector_size(compiler->blocks)-1;
    block_t* prev = compiler->blocks + prev_p;
    size_t buffer_size = vector_size(compiler->buffer);
    prev->size = buffer_size - prev->buffer;
    prev->end = compiler->guest;
    point_t* points = compiler->points;
    size_t end = vector_size(points);
    for (size_t id = 0; id < end; id++) {
        uint8_t* p = points[id].point;
        if (!has_block(compiler, p)) {
            compiler->guest = p;
            block_start(compiler);
            return 1;
        }
    }
    return 0;
}
int emulate(compiler_t* compiler, X86_64* buf) {
    int do_jump = 0;
    switch (buf->type) {
        case RET:
            do_jump = 1;
            [[fallthrough]];
        case CALL:
            if (buf->dst.type == IMM) {
                const char* name = manager_dl_get_plt(compiler->guest + buf->dst.imm);
                if (manager_is_noret(name)) do_jump = 1;
            }
            [[fallthrough]];
        case PUSH: case POP:
            compiler->flags |= NEED_ENTRY;
            break;
        case JO ... JG:
            push_jump(compiler, buf->dst.imm);
            break;
        case JMP:
            if (buf->dst.type == IMM) {
                int imm = buf->dst.imm;
                push_jump(compiler, imm);
                // tail-optimize
                if (compiler->guest + imm < compiler->start) {
                    compiler->flags |= NEED_TAIL | NEED_ENTRY;
                }
            }
            do_jump = 1;
            break;
        case HLT:
            compiler->flags &= ~NEED_ENTRY;
            do_jump = 1;
            break;
    }
    if (do_jump || search_point(compiler, compiler->guest)) {
        return jump(compiler);
    }
    return 1;
}
int block_compare(const void *a, const void *b) {
    const block_t* ba = (const block_t*)a;
    const block_t* bb = (const block_t*)b;
    return (ba->start > bb->start) - (ba->start < bb->start);
}
void decode_step(compiler_t* compiler) {
    X86_64* buf;
    // TODO: flags
    block_start(compiler);
    do {
        size_t buf_p = vector_push(vector_p(compiler->buffer));
        size_t size_p = vector_push(vector_p(compiler->sizes));
        buf = compiler->buffer + buf_p;
        uint8_t* prev_guest = compiler->guest;
        decode(compiler, buf);
        uint8_t* cur_guest = compiler->guest;
        compiler->sizes[size_p] = cur_guest - prev_guest;
    } while (emulate(compiler, buf));
    qsort(
        compiler->blocks,
        vector_size(compiler->blocks),
        sizeof(block_t),
        block_compare
    );
    logger_deb("End decode, blocks: %i", vector_size(compiler->blocks));
}
void encode_step(compiler_t* compiler, block_t* block) {
    compiler->guest = block->start;
    compiler->reader = block->buffer;
    if (block->start == compiler->start) {
        compiler->entry = cache_get_host(compiler->cache);
        emit_entry(compiler);
    }
    uint32_t end = block->buffer + block->size;
    while (compiler->reader < end) {
        point_t* p = search_point(compiler, compiler->guest);
        if (p) p->host = cache_get_host(compiler->cache);
        encode(compiler, skip(compiler));
    };
}
void patch_step(compiler_t* compiler) {
    size_t patches_size = vector_size(compiler->patches);
    logger_deb("Patch %i jumps", patches_size);
    for (size_t i = 0; i < patches_size; i++) {
        patch_t* patch = compiler->patches + i;
        point_t* point = search_point(compiler, patch->guest);
        if (point) {
            emit_jump(patch->host, point->host);
        } else logger_err("Compiler: Cannot patch jump");
    }
}

uint32_t* compiler_step(compiler_t* compiler, struct _Cache* cache, uint8_t* guest) {
    struct timespec t_start, t_end;
    if (debugger_enabled()) {
        logger_deb("Start compile: %p at %p", guest, cache_get_host(cache));
        clock_gettime(CLOCK_MONOTONIC, &t_start);
    }
    compiler->cache = cache;
    compiler->guest = guest;
    compiler->start = guest;

    decode_step(compiler);
    cache_start_block(cache, cache_search(cache, guest));
    size_t end = vector_size(compiler->blocks);
    for (size_t i = 0; i < end; i++) {
        logger_log("start block %i", i);
        block_t* block = compiler->blocks + i;
        encode_step(compiler, block);
    }

    patch_step(compiler);
    if (debugger_enabled()) {
        clock_gettime(CLOCK_MONOTONIC, &t_end);
        uint64_t nseconds = (uint64_t)(t_end.tv_sec - t_start.tv_sec) * 1000000000ULL + 
                    (t_end.tv_nsec - t_start.tv_nsec);
        logger_deb("Compile finish, time: %li nseconds\n", nseconds);
    }
    cache_end_block(cache);
    return compiler->entry;
}

X86_64* prev(compiler_t* compiler) {
    return compiler->buffer + compiler->reader - 2;
}
X86_64* next(compiler_t* compiler) {
    return compiler->buffer + compiler->reader;
}
X86_64* skip(compiler_t* compiler) {
    X86_64* buf = compiler->buffer + compiler->reader;
    if (debugger_enabled()) {
        print_x86_64(buf);
        if (buf->type == CALL && buf->dst.type == IMM) {
            const char* name = manager_dl_get_plt(compiler->guest + buf->dst.imm);
            if (name) printf("\t<%s@plt>\n", name);
        }
    }
    compiler->guest += compiler->sizes[compiler->reader];
    compiler->reader++;
    return buf;
}