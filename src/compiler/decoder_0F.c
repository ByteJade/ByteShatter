#include "decoder.h"
#include "compiler.h"
#include "../tools/logger.h"
#include <stdint.h>

void decode_0F(compiler_t* compiler, X86_64* buf, uint8_t byte) {
    switch (byte) {
        case 0x01: {
            uint8_t modrm = fetch8(compiler);
            buf->type = NOP;
            if ((modrm >> 6) != 3) {
                // SGDT m, SIDT m, LGDT m, LIDT m, SMSW r/m16, -, LMSW r/m16, INVLPG m
                goto error;
            } // XGETBV, XSETBV, SWAPGS, RDTSCP, CLAC, STAC
        } break;
        case 0x05:
            buf->type = SYSCALL;
            break;
        case 0xae: // incsspq
            fetch8(compiler);
            [[fallthrough]];
        case 0x0B: // UD2
            buf->type = NOP;
            break;
        case 0x1E:
            buf->type = EBR;
            fetch8(compiler); // rdsspq - c8, ebr - fa
            break;
        case 0x10:
            buf->type = MOVSS;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x11:
            buf->type = MOVSS;
            if (buf->prefix != REPN && buf->prefix != REPE)
                buf->type = MOVUPS;
            decode_rm_r_XMM(compiler, buf,1);
            break;
        case 0x1F:
            buf->type = NOP;
            decode_rm(compiler, &buf->dst, fetch8(compiler), buf->rex);
            break;
        case 0x28:
            buf->type = MOVAPD;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x29:
            buf->type = MOVAPD;
            decode_rm_r_XMM(compiler, buf,1);
            break;
        case 0x2A:
            buf->type = CVTSI2SS;
            decode_r_rm_XMM(compiler, buf,0);
            break;
        case 0x2C:
            buf->type = CVTSS2SI;
            decode_rm_r_XMM(compiler, buf,0);
            break;
        case 0x2E:
            if (buf->type == 0x66) buf->type = UCOMISS;
            else buf->type = UCOMISD;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x2F:
            if (buf->type == 0x66) buf->type = COMISS;
            else buf->type = COMISD;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x40 ... 0x4F:
            buf->type = CMOVO + (byte&0xF);
            decode_r_rm(compiler, buf);
            break;
        case 0x57:
        case 0xEF:
            buf->type = PXOR;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x58:
            buf->type = ADDSS;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x59:
            buf->type = MULSS;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x5A:
            buf->type = CVTSS2SD;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x5C:
            buf->type = SUBSS;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x5E:
            buf->type = DIVSS;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x61:
            buf->type = PUNPCKLWD;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x67:
            buf->type = PACKUSWB;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x69:
            buf->type = PUNPCKHWD;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x6C:
            buf->type = PUNPCKLQDQ;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x6E:
            buf->type = MOVD;
            decode_r_rm_XMM(compiler, buf,0);
            break;
        case 0x6F:
            buf->type = MOVQ;
            decode_r_rm_XMM(compiler, buf,1);
            break;
        case 0x71:
        case 0x72:
            buf->size = 128;
            uint8_t modrm = fetch8(compiler);
            buf->dst.type = REG|XMM;
            buf->dst.reg = modrm&7;
            buf->src.type = IMM;
            buf->src.imm = fetch8_imm(compiler);
            uint8_t type = (modrm >> 3)&7;
            if (type == 2) {
                buf->type = PSRLW;
            } else {
                logger_err("TODO: simd shifts %i", type);
                logger_fatal();
            }
            break;
        case 0x76:
            buf->type = PCMPEQD;
            buf->size = 128;
            decode_r_rm_XMM(compiler, buf,0);
            break;
        case 0x7E: {
            if (buf->prefix == 0xF3) {
                buf->type = MOVQ;
                uint8_t modrm = fetch8(compiler);
                decode_rm(compiler, &buf->src, modrm, buf->rex);
                buf->dst.type = REG|XMM;
                buf->dst.reg = (modrm>>3)&7;
            } else {
                buf->type = MOVD;
                uint8_t modrm = fetch8(compiler);
                decode_rm(compiler, &buf->dst, modrm, buf->rex);
                buf->src.type = REG|XMM;
                buf->src.reg = (modrm>>3)&7;
            }
        } break;
        case 0xD6:
        case 0x7F:
            buf->type = MOVQ;
            decode_rm_r_XMM(compiler, buf,1);
            break;
        case 0x80 ... 0x8F:
            buf->type = JO + (byte&0xF);
            buf->dst.type = IMM;
            buf->dst.imm = fetch32_imm(compiler);
            break;
        case 0x90 ... 0x9F:
            buf->size = 8;
            buf->reverse = 1;
            buf->type = SETO + (byte&0xF);
            decode_rm(compiler, &buf->dst, fetch8(compiler), buf->rex);
            break;
        case 0xA2:
            buf->type = CPUID;
            break;
        case 0xAF:
            buf->type = IMUL;
            decode_r_rm(compiler, buf);
            break;
        case 0xB6:
            buf->size = 8;
            buf->type = MOVZX;
            decode_r_rm(compiler, buf);
            break;
        case 0xB7:
            buf->size = 16;
            buf->type = MOVZX;
            decode_r_rm(compiler, buf);
            break;
        case 0xBE:
            buf->size = 8;
            buf->type = MOVSX;
            decode_r_rm(compiler, buf);
            break;
        case 0xBF:
            buf->size = 16;
            buf->type = MOVSX;
            decode_r_rm(compiler, buf);
            break;
        case 0xB0:
            buf->size = 8;
            [[fallthrough]];
        case 0xB1:
            buf->type = CMPXCHG;
            decode_rm_r(compiler, buf);
            break;
        case 0xC0:
            buf->size = 8;
            [[fallthrough]];
        case 0xC1:
            buf->type = XADD;
            decode_rm_r(compiler, buf);
            break;
        case 0xC6:
            buf->type = SHUFPS;
            buf->size = 128;
            decode_r_rm_XMM(compiler, buf, 1);
            buf->dst.type |= IMM;
            buf->dst.imm = fetch8_imm(compiler);
            break;
        case 0xD4:
            buf->type = PADDQ;
            buf->size = 128;
            decode_r_rm_XMM(compiler, buf, 1);
            break;
        case 0xDB:
            buf->type = PAND;
            buf->size = 128;
            decode_r_rm_XMM(compiler, buf, 1);
            break;
        default: error:
            logger_err("Unknown instruction: 0x0F 0x%X", byte);
            logger_fatal();
    }
}