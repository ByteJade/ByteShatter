#ifndef ENCODER_H
#define ENCODER_H

#include "decoder.h"

extern const uint8_t x86_regs[];
#define TSP 28
#define TLS 27

#define UNK 0xFFFFFFFF

#define ADRP 0x90000000

#define ASF 0x80000000
#define SIGN 0x20000000

#define MOVN_I 0x12800000
#define MOVZ_I 0x52800000
#define MOVK_I 0x72800000

#define ADD_R 0x0B000000
#define ADDS_R ADD_R | SIGN
#define SUB_R 0x4B000000
#define SUBS_R SUB_R | SIGN
#define ADD_I 0x11000000
#define ADDS_I ADD_I | SIGN
#define SUB_I 0x51000000
#define SUBS_I SUB_I | SIGN

#define AND_R 0x0A000000
#define ADC_R 0x1A000000
#define ORR_R 0x2A000000
#define ADCS_R 0x3A000000
#define EOR_R 0x4A000000
#define SBC_R 0x5A000000
#define ANDS_R 0x6A000000
#define SBCS_R 0x7A000000
#define SMUL_R 0x1B000000
#define UMULH_R 0x9BC07C00
#define MSUB_R 0x1B008000
#define SDIV_R 0x1AC00C00

#define LSL_R 0x1AC02000
#define LSR_R 0x1AC02400
#define ASR_R 0x1AC02800
#define ROR_R 0x1AC02C00
#define MOVN_R 0x2A2003E0

#define SBFM 0x93400000
#define UBFM 0xD3400000

#define MSF 0x40000000

#define STR 0xB9000000
#define STRH 0x79000000
#define STRB 0x39000000
#define STUR 0xB8000000
#define STURH 0x78000000
#define STURB 0x38000000
#define STR_PRE 0xB8000C00
#define STR_POST 0xB8000400
#define STP_PRE 0x29800000
#define STP_POST 0x28800000

#define LDR 0xB9400000
#define LDRH 0x79400000
#define LDRB 0x39400000
#define LDUR 0xB8400000
#define LDURH 0x78400000
#define LDURB 0x38400000
#define LDR_PRE 0xB8400C00
#define LDR_POST 0xB8400400
#define LDP_PRE 0x29C00000
#define LDP_POST 0x28C00000
#define LDRSH 0x79C00000
#define LDRSB 0x39C00000

#define ST_GRP 0x08000000
#define LD_GRP 0x08400000
#define LDS_GRP 0x08800000
#define STN_GRP 0x0C000000
#define LDN_GRP 0x0C400000
#define D_GRP 0xF0000000
#define W_GRP 0xB0000000
#define H_GRP 0x70000000
#define B_GRP 0x30000000
#define U_GRP 0x01000000

#define BR 0xD61F0000
#define BLR 0xD63F0000
#define BRK 0xD4200000
#define RET_R 0xD65F0000

#define BEQ 0x54000000
#define BNE 0x54000001
#define BCS 0x54000002
#define BLO 0x54000003
#define BMI 0x54000004
#define BPL 0x54000005
#define BHI 0x54000008
#define BLS 0x54000009
#define BGE 0x5400000A
#define BLT 0x5400000B
#define BGT 0x5400000C
#define BLE 0x5400000D
#define B 0x14000000
#define BL 0x94000000

#define CBZ 0xB4000000

#define CSETB  0x1a9f27e0 // csinc w0, wzr, wzr, cs
#define CSETAE 0x1a9f37e0 // csinc w0, wzr, wzr, cc
#define CSETE  0x1a9f17e0 // csinc w0, wzr, wzr, ne
#define CSETNE 0x1a9f07e0 // csinc w0, wzr, wzr, eq
#define CSETA  0x1a9f97e0 // csinc w0, wzr, wzr, ls
#define CSETBE 0x1a9f87e0 // csinc w0, wzr, wzr, hi
#define CSETS  0x1a9f57e0 // csinc w0, wzr, wzr, pl
#define CSETNS 0x1a9f47e0 // csinc w0, wzr, wzr, mi
#define CSETL  0x1a9fa7e0 // csinc w0, wzr, wzr, ge
#define CSETGE 0x1a9fb7e0 // csinc w0, wzr, wzr, lt
#define CSETLE 0x1a9fc7e0 // csinc w0, wzr, wzr, gt
#define CSETG  0x1a9fd7e0 // csinc w0, wzr, wzr, le

#define CSELB 0x1A803000 // csel w0, w0, w0, cc
#define CSELAE 0x1A802000 // csel w0, w0, w0, cs
#define CSELE 0x1A800000 // csel w0, w0, w0, eq
#define CSELNE 0x1A801000 // csel w0, w0, w0, ne
#define CSELBE 0x1A809000 // csel w0, w0, w0, ls
#define CSELA 0x1A808000 // csel w0, w0, w0, hi
#define CSELS 0x1A804000 // csel w0, w0, w0, mi
#define CSELNS 0x1A805000 // csel w0, w0, w0, pl
#define CSELL 0x1A80B000 // csel w0, w0, w0, lt
#define CSELGE 0x1A80A000 // csel w0, w0, w0, ge
#define CSELLE 0x1A80D000 // csel w0, w0, w0, l3
#define CSELG 0x1A80C000 // csel w0, w0, w0, gе

#define NSF 0x00400000

#define EOR_N 0x6E201C00
#define ADD_N 0x1E202800
#define MUL_N 0x1E200800
#define SUB_N 0x1E203800
#define DIV_N 0x1E201800
#define CMPE_N 0x1E202010
#define CMP_N 0x1E202000
#define FCVTU_N 0x1E22C000
#define FCVT_N 0x1e624000
#define LDR_N 0xBD400000
#define STR_N 0xBD000000

#define MOV_N 0x4EA01C00
#define FMOV_N 0x9E660000
#define FMOVR_N 0x9E670000
#define FCVTNS 0x1E200000
#define FCVTZS 0x1E780000
#define SCVTF_N 0x1E220000
#define ST1_N 0x4C007000
#define ZIP1_N 0x4EC03800
#define ZIP1H_N 0x4E403800
#define ZIP2H_N 0x4E407800
#define UZP1_N 0x4E801800
#define UZP2_N 0x4E805800

#define CMEQ_N 0x6EA08C00
#define USHR_N 0x6F100400
#define PADD_N 0x4EE08400
#define PAND_N 0x4E201C00
#define SQXTUN_N 0x2E212800
#define SQXTUN2_N 0x6E212800

struct compiler_t;

void emit_entry(struct compiler_t* compiler);
void emit_jump(uint32_t* dst, uint32_t* target);
void emit_call(uint32_t* dst, uint32_t* target);
void encode(struct compiler_t* compiler, X86_64* buf);

#endif