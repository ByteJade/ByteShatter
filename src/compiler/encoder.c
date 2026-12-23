#include "encoder.h"
#include "compiler.h"
#include "cache.h"
#include "../tools/vector.h"
#include "../tools/logger.h"
#include "../printers/printer_x86_64.h"
#include "decoder.h"
#include <stdint.h>

#define SC1R 10
#define SC2R 11
#define SC3R 12
#define XZR 31
#define SCN 16

const uint8_t x86_regs[] = {
    8, 3, 2, 19,
    TSP, 29, 1, 0,
    4, 5, 6, 7,
    20, 21, 22, 23,
};
uint32_t math_group[] = {
    ADDS_R, ORR_R, ADCS_R, SBCS_R,
    ANDS_R, SUBS_R, EOR_R, SUBS_R,
};
uint32_t neon_group[] = {
    EOR_N,
    ADD_N, NSF|ADD_N,
    MUL_N, NSF|MUL_N,
    SUB_N, NSF|SUB_N,
    DIV_N, NSF|DIV_N,
    FCVTU_N, FCVT_N,
    CMP_N, NSF|CMP_N,
    CMPE_N, NSF|CMPE_N,
};
uint32_t cset_group[] = {
    CSETB, CSETAE,
    CSETE, CSETNE,
    CSETBE, CSETA,
    CSETS, CSETNS,
    UNK, UNK,
    CSETL, CSETGE,
    CSETLE, CSETG
};
uint32_t csel_group[] = {
    CSELB, CSELAE,
    CSELE, CSELNE,
    CSELBE, CSELA,
    CSELS, CSELNS,
    UNK, UNK,
    CSELL, CSELGE,
    CSELLE, CSELG,
};
uint32_t jcc_group[] = {
    UNK, UNK,
    BLO, BCS,
    BEQ, BNE,
    BLS, BHI,
    BMI, BPL,
    UNK, UNK,
    BLT, BGE,
    BLE, BGT,
};

void emit_imm(Cache* cache, int64_t imm, uint8_t dst) {
    if (imm >= 0 && imm <= INT16_MAX) {
        cache_emit(cache, ASF|MOVZ_I | (imm << 5) | dst);
    } else if (imm < 0 && ~imm <= INT16_MAX) {
        cache_emit(cache, ASF|MOVN_I | ((((~imm)&0xFFFF) << 5)) | dst);
    } else {
        uint16_t a = imm & 0xFFFF;
        uint16_t b = (imm>>16) & 0xFFFF;
        cache_emit(cache, ASF|MOVZ_I | (a << 5) | dst);
        if (b) cache_emit(cache, ASF|MOVK_I | (1 << 21) | (b << 5) | dst);
        if (imm >= INT32_MIN && imm <= INT32_MAX) {
            if (imm < 0) cache_emit(cache, SBFM | (31 << 10) | (dst << 5) | dst);
            return;
        }
        uint16_t c = (imm>>32) & 0xFFFF;
        uint16_t d = imm>>48;
        if (c) cache_emit(cache, ASF|MOVK_I | (2 << 21) | (c << 5) | dst);
        if (d) cache_emit(cache, ASF|MOVK_I | (3 << 21) | (d << 5) | dst);
    }
}
void emit_add_signed(Cache* cache, uint8_t dst, uint8_t src, int64_t imm, uint32_t size) {
    if (imm > 4095 || imm < -4096) {
        emit_imm(cache, imm, SC2R);
        cache_emit(cache, size|ADD_R | (dst) | (src<<5) | (SC2R<<16));
    } else {
        if (imm > 0)
            cache_emit(cache, size|ADD_I | (dst) | (src<<5) | (imm<<10));
        else cache_emit(cache, size|SUB_I | (dst) | (src<<5) | (-imm<<10));
    }
}
uint16_t emit_rip(compiler_t* compiler, operand_t* op, uint8_t dst) {
    uint64_t full = (uint64_t)(compiler->guest + op->imm);
    int64_t target = full & ~0xFFF;
    int64_t current = (uint64_t)(cache_get_host(compiler->cache)) & ~0xFFF;
    int64_t delta = (target - current) >> 12;
    if (delta < -0x100000LL || delta > 0xFFFFFLL) {
        logger_err("Too large rip distance");
    }
    cache_emit(compiler->cache, ADRP | ((delta & 0x3) << 29) | (((delta >> 2) & 0x7FFFF) << 5) | dst);
    return full & 0xFFF;
}
void emit_address(compiler_t* compiler, uint8_t dst, operand_t* op, X86_64* buf) {
    uint8_t t = op->type;
    Cache* cache = compiler->cache;
    if (op->type == (MEM|IMM)) {
        if (buf->prefix == FS) {
            emit_add_signed(cache, dst, TLS, op->imm, ASF);
        } else {
            int full = emit_rip(compiler, op, dst);
            if (full) emit_add_signed(cache, dst, dst, full, ASF);
        }
    } else if (op->type&IDX) {
        if (t&REG) {
            cache_emit(cache, ASF|ADD_R | (dst) | (x86_regs[op->reg]<<5) | (op->scale<<10) | (x86_regs[op->idx]<<16));
        } else cache_emit(cache, ASF|ADD_R | (dst) | (XZR<<5) | (op->scale<<10) | (x86_regs[op->idx]<< 16));
        if ((t&IMM) && op->imm != 0) {
            emit_add_signed(cache, dst, dst, op->imm, ASF);
        }
    }else {
        if (t&IMM) {
            emit_add_signed(cache, dst, x86_regs[op->reg], op->imm, ASF);
        } else {
            cache_emit(cache, ASF|ADD_I | (dst) | (x86_regs[op->reg]<<5));
        }
    }
}
void emit_mem(compiler_t* compiler, uint32_t grp, operand_t* op, X86_64* buf, int fast) {
    switch (buf->size) {
        case 128: grp |= 0x30800000; break;
        case 64: grp |= D_GRP; break;
        case 32: grp |= W_GRP; break;
        case 16: grp |= H_GRP; break;
        case 8:  grp |= B_GRP; break;
    }
    Cache* cache = compiler->cache;
    if (op->type == (MEM|REG|IMM) &&
        op->imm >= -256 && op->imm <= 255) {
        cache_emit(cache, grp | ((op->imm&0x1FF)<<12)|(x86_regs[op->reg]<<5));
        return;
    }
    grp |= U_GRP;
    if (op->type == (MEM|REG)) {
        cache_emit(cache, grp | (x86_regs[op->reg]<<5));
    } else if (op->type == (MEM|IMM)) {
        int factor = buf->size/8;
        if (buf->prefix == FS) {
            emit_add_signed(cache, SC1R, TLS, op->imm, ASF);
            cache_emit(cache, grp | (SC1R<<5));
        } else {
            int full;
            if (!fast) full = emit_rip(compiler, op, SC1R);
            else full = (uint64_t)(compiler->guest + op->imm) & 0xFFF;
            full /= factor;
            cache_emit(cache, grp | (full << 10) | (SC1R<<5));
        }
    } else {
        if (!fast) emit_address(compiler, SC1R, op, buf);
        cache_emit(cache, grp | (SC1R<<5));
    }
}
void emit_math(compiler_t* compiler, X86_64* buf, uint32_t opcode) {
    uint8_t src;
    uint8_t dst;
    Cache* cache = compiler->cache;
    if (buf->src.type == IMM) {
        if (buf->src.imm) {
            emit_imm(cache, buf->src.imm, SC3R);
            src = SC3R;
        } else src = XZR;
    } else if (buf->src.type == REG) {
        src = x86_regs[buf->src.reg];
    } else if (buf->src.type) {
        emit_mem(compiler, LD_GRP|SC2R, &buf->src, buf, 0);
        src = SC2R;
    } else src = 0;
    if (buf->dst.type&MEM) {
        emit_mem(compiler, LD_GRP|SC2R, &buf->dst, buf, 0);
        dst = SC2R;
    } else dst = x86_regs[buf->dst.reg];
    
    uint32_t sf = (buf->size == 64) * ASF;
    opcode |= sf;
    if (buf->type >= XADD) cache_emit(cache, sf | ADD_I | SC3R | (dst<<5));
    if (buf->type == CMP || buf->type == TEST) {
        cache_emit(cache, opcode | XZR | (dst<<5) | (src<<16));
    } else if (buf->type == NEG) {
        cache_emit(cache, opcode | (dst) | (XZR<<5) | (dst<<16));
    } else if (buf->type == XCHG) {
        cache_emit(cache, opcode | (SC3R) | (dst<<5));
        cache_emit(cache, opcode | (dst) | (src<<5));
        cache_emit(cache, opcode | (src) | (SC3R<<5));
        if (buf->dst.type&MEM) emit_mem(compiler, ST_GRP|dst, &buf->dst, buf, 1);
    }else {
        cache_emit(cache, opcode | dst | (dst<<5) | (src<<16));
        if (buf->dst.type&MEM) emit_mem(compiler, ST_GRP|dst, &buf->dst, buf, 1);
        else if (buf->size < 32) {
            cache_emit(cache, 0x12000c00 | dst | (dst<<5) | ((buf->size/4-1)<<12));
        }
    }
    if (buf->type >= XADD) cache_emit(cache, sf | ADD_I | src | (SC3R<<5));
}
void emit_shift(compiler_t* compiler, X86_64* buf, uint32_t opcode) {
    uint8_t src;
    uint8_t dst = x86_regs[buf->dst.reg];
    if (buf->src.type == IMM) {
        emit_imm(compiler->cache, buf->src.imm, SC3R);
        src = SC3R;
    } else src = x86_regs[buf->src.reg];
    uint32_t sf = (buf->size == 64) * ASF;
    cache_emit(compiler->cache, sf | opcode | dst | (dst<<5) | (src<<16));
}
void emit_neon(compiler_t* compiler, X86_64* buf, uint32_t opcode) {
    uint8_t dst = buf->dst.reg;
    uint8_t src = buf->src.reg;
    if (buf->type%2) buf->size = 64;
    if (buf->dst.type & MEM) {
        emit_mem(compiler, LDN_GRP|SCN, &buf->dst, buf, 0);
        dst = SCN;
    } else if (buf->src.type & MEM) {
        emit_mem(compiler, LDN_GRP|SCN, &buf->src, buf, 0);
        src = SCN;
    }
    if (buf->type >= UCOMISS)
        cache_emit(compiler->cache, opcode | (dst<<5) | (src<<16));
    else if (buf->type >= CVTSS2SD)
        cache_emit(compiler->cache, opcode | (dst) | (src<<5));
    else cache_emit(compiler->cache, opcode | (dst) | (dst<<5) | (src<<16));
    if (buf->dst.type & MEM) emit_mem(compiler, STN_GRP|SCN, &buf->dst, buf, 1);
}
void emit_patch(compiler_t* compiler, X86_64* buf) {
    size_t patch_p = vector_push(vector_p(compiler->patches));
    patch_t* patch = compiler->patches + patch_p;
    patch->host = cache_get_host(compiler->cache);
    patch->guest = compiler->guest + buf->dst.imm;
    cache_emit(compiler->cache, buf->type);
}
void emit_branch(compiler_t* compiler, X86_64* buf, uint32_t opcode) {
    if (buf->dst.type == IMM) {
        if (buf->type == CALL) {
            uint32_t block_id = cache_search(compiler->cache, compiler->guest + buf->dst.imm);
            uint32_t* target = cache_get_address(compiler->cache, block_id);
            if (target) {
                int32_t offset = target - cache_get_host(compiler->cache);
                cache_emit(compiler->cache, BL | (offset & 0x3FFFFFF));
            } else {
                cache_emit(compiler->cache, ASF|ADD_I | 31 | (TSP<<5));
                cache_emit(compiler->cache, BRK | (block_id<<5));
            }
        } else emit_patch(compiler, buf);
    } else {
        if (buf->type == JMP && (compiler->flags&NEED_TAIL))
            cache_emit(compiler->cache, MSF|LDR_POST | (8<<12) | 30 | (TSP<<5));
        cache_emit(compiler->cache, ASF|ADD_I | 31 | (TSP<<5));
        uint8_t dst;
        if (buf->dst.type&MEM) {
            emit_mem(compiler, LD_GRP|SC1R, &buf->dst, buf, 0);
            dst = SC1R;
        } else dst = x86_regs[buf->dst.reg];
        cache_emit(compiler->cache, opcode | (dst << 5));
    }
}
void emit_mov(compiler_t* compiler, X86_64* buf, int sx) {
    if (buf->dst.type == REG) {
        uint8_t dst = x86_regs[buf->dst.reg];
        if (buf->src.type == IMM) {
            emit_imm(compiler->cache, buf->src.imm, dst);
        } else if (buf->src.type == REG) {
            if (sx) {
                if (buf->size > 32) {
                    buf->size = 32;
                }
                cache_emit(compiler->cache, SBFM | dst | (x86_regs[buf->src.reg]<<5) | ((buf->size-1) << 10));
            } else cache_emit(compiler->cache, ASF|ADD_I | dst | (x86_regs[buf->src.reg]<<5));
        } else {
            if (sx && buf->size > 32) {
                buf->size = 32;
                emit_mem(compiler, 0x08000000|SX_GRP | dst, &buf->src, buf, 0);
            } else emit_mem(compiler, LD_GRP|(SX_GRP*sx)|dst, &buf->src, buf, 0);
        }
    } else {
        uint8_t src;
        if (buf->src.type == IMM) {
            if (buf->src.imm) {
                emit_imm(compiler->cache, buf->src.imm, SC3R);
                src = SC3R;
            } else src = XZR;
        } else src = x86_regs[buf->src.reg];
        emit_mem(compiler, ST_GRP|src, &buf->dst, buf, 0);
    }
}
int emit_pre_push(compiler_t* compiler, X86_64* buf, int shift) {
    int dst = SC2R + shift;
    if (buf->dst.type == IMM) {
        emit_imm(compiler->cache, buf->dst.imm, dst);
        return dst;
    } if (buf->dst.type&MEM) {
        emit_mem(compiler, LD_GRP|dst, &buf->dst, buf, 0);
        return dst;
    } if (buf->dst.reg == RSP) {
        cache_emit(compiler->cache, ASF|ADD_I | dst | (TSP<<5));
        return dst;
    }
    return x86_regs[buf->dst.reg];
}
void emit_push(compiler_t* compiler, X86_64* buf) {
    uint8_t dst = emit_pre_push(compiler, buf, 0);
    X86_64* n = next(compiler);
    if (n->type == PUSH) {
        skip(compiler);
        uint8_t dst1 = emit_pre_push(compiler, n, 1);
        cache_emit(compiler->cache, ASF|STP_PRE | ((-16&0x3FE)<<12) | dst1 | (TSP<<5) | (dst<<10));
        return;
    }else cache_emit(compiler->cache, MSF|STR_PRE | ((-8&0x1FF)<<12) | dst | (TSP<<5));
}
void emit_pop(compiler_t* compiler, X86_64* buf) {
    if (buf->dst.type&MEM) {
        logger_err("pop []; not supported");
    } else {
        uint8_t dst = x86_regs[buf->dst.reg];
        X86_64* n = next(compiler);
        if (n->type == POP && n->dst.type == REG) {
            skip(compiler);
            uint8_t dst1 = x86_regs[n->dst.reg];
            cache_emit(compiler->cache, ASF|LDP_POST | (16<<12) | dst | (TSP<<5) | (dst1<<10));
        } else cache_emit(compiler->cache, MSF|LDR_POST | (8<<12) | dst | (TSP<<5));
    }
}
void emit_entry(struct compiler_t* compiler) {
    if (compiler->flags&NEED_ENTRY) {
        cache_emit(compiler->cache, MSF|STR_PRE | ((-8&0x1FF)<<12) | (TSP<<5) | 30);
    }
}
void emit_ret(struct compiler_t* compiler) {
    cache_emit(compiler->cache, MSF|LDR_POST | (8<<12) | 30 | (TSP<<5));
    cache_emit(compiler->cache, RET_R | (30 << 5));
}
void emit_jump(uint32_t* dst, uint32_t* target) {
    int64_t delta = target - dst;
    uint32_t type = *dst;
    logger_log("patch %s", instr_types[type]);
    if (type == JMP) {
        *dst = B | (delta & 0x3FFFFFF);
    } else {
        *dst = jcc_group[type - JO] | ((delta & 0x7FFFF) << 5);
    }
}
void emit_call(uint32_t* dst, uint32_t* target) {
    int32_t offset = target - dst;
    *dst = BL | (offset & 0x3FFFFFF);
    __builtin___clear_cache(dst, dst+1);
}
void encode(compiler_t* compiler, X86_64* buf) {
    Cache* cache = compiler->cache;
    switch (buf->type) {
        case MOVZX: emit_mov(compiler, buf, 0); break;
        case MOVSX: emit_mov(compiler, buf, 1); break;
        case MOV: emit_mov(compiler, buf, 0); break;
        case PUSH: emit_push(compiler, buf); break;
        case POP: emit_pop(compiler, buf); break;
        case LEA: emit_address(compiler, x86_regs[buf->dst.reg], &buf->src, buf); break;
        case XADD: emit_math(compiler, buf, ADDS_R); break;
        case CMPXCHG: {
            emit_mem(compiler, LD_GRP|SC1R, &buf->dst, buf, 0);
            cache_emit(cache, ASF|SUBS_R | XZR | (x86_regs[RAX] << 5) | (SC1R << 16));
            size_t prev = cache->count;
            cache_emit(cache, 0);
            emit_mem(compiler, ST_GRP|x86_regs[buf->src.reg], &buf->dst, buf, 0);
            cache_emit(cache, B | 2);
            size_t cur = cache->count;
            cache->host[prev] = BNE | ((cur - prev) << 5);
            cache_emit(cache, ASF|ADD_I | x86_regs[RAX] | (SC1R << 5));
        } break;
        case NOT: {
            uint32_t sf = (buf->size == 64) * ASF;
            uint8_t reg = x86_regs[buf->dst.reg];
            cache_emit(cache, sf | MOVN_R | reg | (reg<<16));
        } break;
        case INC: {
            uint8_t dst = x86_regs[buf->dst.reg];
            cache_emit(cache, ASF|ADDS_I | dst | (dst << 5) | (1 << 10));
        } break;
        case DEC: {
            uint8_t dst = x86_regs[buf->dst.reg];
            cache_emit(cache, ASF|SUBS_I | dst | (dst << 5) | (1 << 10));
        } break;
        case SUB:
            if (buf->dst.type == REG && buf->src.type == IMM) {
                uint8_t dst = x86_regs[buf->dst.reg];
                emit_add_signed(cache, dst, dst, -buf->src.imm, SIGN|(ASF*(buf->size==64)));
                break;
            } else emit_math(compiler, buf, SUBS_R);
            break;
        case ADD:
            if (buf->dst.type == REG && buf->src.type == IMM) {
                uint8_t dst = x86_regs[buf->dst.reg];
                emit_add_signed(cache, dst, dst, buf->src.imm, SIGN|(ASF*(buf->size==64)));
            } else emit_math(compiler, buf, ADDS_R);
            break;
        case OR: case ADC: case SBB:
        case AND: case XOR: case CMP: {
            uint32_t opcode = math_group[buf->type - ADD];
            emit_math(compiler, buf, opcode);
        } break;
        case PXOR ... COMISD: {
            uint32_t opcode = neon_group[buf->type - PXOR];
            emit_neon(compiler, buf, opcode);
        } break;
        case SETB ... SETG: {
            uint32_t opcode = cset_group[buf->type - SETB];
            cache_emit(cache, opcode | x86_regs[buf->dst.reg]);
        } break;
        case CMOVB ... CMOVG: {
            uint32_t opcode = csel_group[buf->type - CMOVB];
            uint8_t dst = x86_regs[buf->dst.reg];
            uint8_t src = x86_regs[buf->src.reg];
            uint32_t sf = ASF * (buf->size == 64);
            cache_emit(cache, sf | opcode | dst | (src << 5) | (dst << 16));
        } break;
        case CVTSS2SI: 
        case CVTSD2SI: {
            uint32_t prefix = NSF * (buf->prefix == REPN);
            cache_emit(cache, prefix | FCVTZS | (x86_regs[buf->dst.reg]) | (buf->src.reg << 5));
        } break;
        case CVTSI2SD:
        case CVTSI2SS:{
            uint32_t prefix = (ASF|NSF) * (buf->prefix == REPN);
            if (buf->src.type&MEM) {
                emit_mem(compiler, LD_GRP|SC1R, &buf->src, buf, 0);
                cache_emit(cache, prefix|SCVTF_N | (buf->dst.reg) | (SC1R << 5));
            } else {
                cache_emit(cache, prefix|SCVTF_N | (buf->dst.reg) | (x86_regs[buf->src.reg]<<5));
            }
        } break;
        case PUNPCKLQDQ: {
            cache_emit(cache, ZIP1_N | buf->dst.reg | (buf->dst.reg << 5) | (buf->src.reg << 16));
        } break;
        case PUNPCKLWD: {
            cache_emit(cache, ZIP1H_N | buf->dst.reg | (buf->dst.reg << 5) | (buf->src.reg << 16));
        } break;
        case PUNPCKHWD: {
            cache_emit(cache, ZIP2H_N | buf->dst.reg | (buf->dst.reg << 5) | (buf->src.reg << 16));
        } break;
        case PCMPEQD: {
            emit_neon(compiler, buf, CMEQ_N);
        } break;
        case PACKUSWB: {
            if (buf->src.type&MEM) {
                logger_err("TODO: PACKUSWB m");
                logger_fatal();
            }
            cache_emit(cache, SQXTUN_N | buf->dst.reg | (buf->dst.reg << 5));
            cache_emit(cache, SQXTUN2_N | buf->dst.reg | (buf->src.reg << 5));
        } break;
        case PSRLW: {
            uint32_t imm = 32 - buf->src.imm;
            cache_emit(cache, USHR_N | (imm << 16) | (buf->dst.reg << 5) | buf->dst.reg);
        } break;
        case PADDQ: {
            emit_neon(compiler, buf, PADD_N);
        } break;
        case PAND: {
            emit_neon(compiler, buf, PAND_N);
        } break;
        case SHUFPS: {
            uint8_t imm = buf->dst.imm;
            if (imm == 0x88) {
                emit_neon(compiler, buf, UZP1_N);
            } else if (imm == 0xDD) {
                emit_neon(compiler, buf, UZP1_N);
            } else {
                logger_err("TODO: SHUFPS imm");
                logger_fatal();
            }
        } break;
        case STOS ... CMPS: { // TODO: SCAS
            size_t prev = 0;
            if (buf->prefix == REPE) {
                prev = cache->count;
                cache_emit(cache, 0);
            }
            uint8_t dst = x86_regs[buf->dst.reg];
            uint8_t src = x86_regs[buf->src.reg];
            uint32_t offset = ((buf->size/8)<<10);
            if (buf->type == STOS) {
                emit_mem(compiler, ST_GRP|src, &buf->dst, buf, 0);
            } else {
                emit_mem(compiler, LD_GRP|SC1R, &buf->src, buf, 0);
                if (buf->type == CMPS) {
                    emit_mem(compiler, LD_GRP|SC2R, &buf->dst, buf, 0);
                    cache_emit(cache, ASF|SUBS_R| XZR | (SC1R << 16) | (SC2R << 5));
                } else {
                    emit_mem(compiler, ST_GRP|SC1R, &buf->dst, buf, 0);
                }
                cache_emit(cache, ASF|ADD_I | src | (src<<5) | offset);
            }
            cache_emit(cache, ASF|ADD_I | dst | (dst<<5) | offset);
            if (buf->prefix == REPE) {
                cache_emit(cache, ASF|SUB_I | x86_regs[RCX] | (x86_regs[RCX] << 5) | (1 << 10));
                if (buf->type == CMPS) {
                    cache_emit(cache, BNE | (2 << 5));
                }
                size_t cur = cache->count;
                cache_emit(cache, B | ((prev - cur) & 0x3FFFFFF));
                cur = cache->count;
                cache->host[prev] = CBZ | x86_regs[RCX] | ((cur - prev) << 5);
            }
        } break;
        case MOVD:
            if (buf->src.type&XMM) cache_emit(cache, FMOV_N | (x86_regs[buf->dst.reg]) | (buf->src.reg << 5));
            else cache_emit(cache, FMOVR_N | (buf->dst.reg) | (x86_regs[buf->src.reg] << 5));
            break; 
        case MOVAPD: 
        case MOVUPS:
            buf->size = 128;
            goto movss;
        case MOVSD:
        case MOVQ:
            buf->size = 64;
            [[fallthrough]];
        case MOVSS:{
            movss:
            if (buf->dst.type & MEM)
                emit_mem(compiler, STN_GRP|buf->src.reg, &buf->dst, buf, 0);
            else if (buf->src.type & MEM)
                emit_mem(compiler, LDN_GRP|buf->dst.reg, &buf->src, buf, 0);
            else cache_emit(cache, MOV_N | (buf->dst.reg) | (buf->src.reg << 5) | (buf->src.reg << 16));
        } break;
        case IDIV: {
            uint8_t src = SC2R;
            if (buf->src.type&MEM) {
                emit_mem(compiler, LD_GRP|SC2R, &buf->src, buf, 0);
            } else src = x86_regs[buf->src.reg];
            uint8_t dst = x86_regs[buf->dst.reg];
            uint32_t sf = ASF * (buf->size == 64);
            cache_emit(cache, sf|ADD_I | SC1R | (dst<<5));
            cache_emit(cache, sf|SDIV_R | (src<<16) | (SC1R<<5) | (dst));
            cache_emit(cache, sf|MSUB_R | (src<<16) | (SC1R<<10) | (dst << 5) | 2);
        } break;
        case MUL: {
            uint8_t src = SC2R;
            uint8_t dst = x86_regs[buf->dst.reg];
            if (buf->src.type&MEM) {
                emit_mem(compiler, LD_GRP|SC2R, &buf->src, buf, 0);
            } else src = x86_regs[buf->src.reg];
            if (buf->size == 64) {
                cache_emit(cache, UMULH_R | (src<<16) | (x86_regs[RAX] << 5) | SC1R);
                cache_emit(cache, ASF|SMUL_R | (src<<16) | (XZR << 10)  | (x86_regs[RAX]<<5) | x86_regs[RAX]);
                cache_emit(cache, 0xAA0003E0 | (SC1R << 16) | x86_regs[RDX]);
            } else {
                // TODO: zero-extended
                cache_emit(cache, ASF|SMUL_R | (src<<16) | (XZR << 10)  | (dst<<5) | dst);
                cache_emit(cache, 0x9360FC00 | 2 | (8 << 5));
            }
        } break;
        case IMUL: {
            uint8_t src = SC2R;
            uint8_t dst = x86_regs[buf->dst.reg];
            if (buf->src.type&MEM) {
                emit_mem(compiler, LD_GRP|SC2R, &buf->src, buf, 0);
            } else src = x86_regs[buf->src.reg];
            if (buf->dst.type == REG) {
                cache_emit(cache, ASF|SMUL_R | (src<<16) | (XZR << 10)  | (dst<<5) | dst);
                cache_emit(cache, 0x9360FC00 | 2 | (8 << 5));
            } else {
                emit_imm(cache, buf->dst.imm, SC1R);
                cache_emit(cache, ASF|SMUL_R | (SC1R<<16) | (XZR << 10) | (src<<5) | dst);
            }
        } break;
        case TEST: emit_math(compiler, buf, ANDS_R); break;
        case XCHG: emit_math(compiler, buf, ADD_I); break;
        case NEG: emit_math(compiler, buf, SUBS_R); break;
        case ROR: emit_shift(compiler, buf, ROR_R); break;
        case SHR: emit_shift(compiler, buf, LSR_R); break;
        case SHL:
        case SAL: emit_shift(compiler, buf, LSL_R); break;
        case SAR: emit_shift(compiler, buf, ASR_R); break;
        case CPUID: // TODO?
        case EBR: case NOP: case HLT: break;
        case LEAVE:
            cache_emit(compiler->cache, ASF|ADD_I | TSP | (29<<5));
            cache_emit(compiler->cache, MSF|LDR_POST | (8<<12) | 29 | (TSP<<5));
            break;
        case JMP: emit_branch(compiler, buf, BR); break;
        case CALL: emit_branch(compiler, buf, BLR); break;
        case RET: emit_ret(compiler); break;
        case JO ... JG: emit_patch(compiler, buf); break;
        case CLTQ: case CLTD:
            cache_emit(cache, SBFM | (31 << 10) | (x86_regs[RAX] << 5) | x86_regs[RAX]);
            if (buf->type == CLTD) cache_emit(cache, 0x937ffc00 | (x86_regs[RAX] << 5) | x86_regs[RDX]); // asr x2, x8, #63
            break;
        default:
            logger_err("Unknown encode: %i", buf->type);
            logger_fatal();
    }
}