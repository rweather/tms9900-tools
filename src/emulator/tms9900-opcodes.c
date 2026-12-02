/*
 * Copyright (C) 2026 Rhys Weatherley
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 * OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 */

#include "tms9900-opcodes.h"
#include <stdio.h>

tms9900_opcode_info_t const tms9900_opcodes[] = {
    /* Opcode type 1 (5 bits) */
    {"SZC",     TMS_OP_SZC,     TMS_T_DUAL_SD},
    {"SZCB",    TMS_OP_SZCB,    TMS_T_DUAL_SD},
    {"S",       TMS_OP_S,       TMS_T_DUAL_SD},
    {"SB",      TMS_OP_SB,      TMS_T_DUAL_SD},
    {"C",       TMS_OP_C,       TMS_T_DUAL_SD},
    {"CB",      TMS_OP_CB,      TMS_T_DUAL_SD},
    {"A",       TMS_OP_A,       TMS_T_DUAL_SD},
    {"AB",      TMS_OP_AB,      TMS_T_DUAL_SD},
    {"MOV",     TMS_OP_MOV,     TMS_T_DUAL_SD},
    {"MOVB",    TMS_OP_MOVB,    TMS_T_DUAL_SD},
    {"SOC",     TMS_OP_SOC,     TMS_T_DUAL_SD},
    {"SOCB",    TMS_OP_SOCB,    TMS_T_DUAL_SD},

    /* Opcode type 2 (6 bits) */
    {"COC",     TMS_OP_COC,     TMS_T_DUAL_S},
    {"CZC",     TMS_OP_CZC,     TMS_T_DUAL_S},
    {"XOR",     TMS_OP_XOR,     TMS_T_DUAL_S},
    {"XOP",     TMS_OP_XOP,     TMS_T_DUAL_S},
    {"LDCR",    TMS_OP_LDCR,    TMS_T_CS},
    {"STCR",    TMS_OP_STCR,    TMS_T_CS},
    {"MPY",     TMS_OP_MPY,     TMS_T_DUAL_S},
    {"DIV",     TMS_OP_DIV,     TMS_T_DUAL_S},

    /* Opcode type 3 (8 bits) */
    {"SRA",     TMS_OP_SRA,     TMS_T_CW},
    {"SRL",     TMS_OP_SRL,     TMS_T_CW},
    {"SLA",     TMS_OP_SLA,     TMS_T_CW},
    {"SRC",     TMS_OP_SRC,     TMS_T_CW},
    {"JMP",     TMS_OP_JMP,     TMS_T_DISP},
    {"JLT",     TMS_OP_JLT,     TMS_T_DISP},
    {"JLE",     TMS_OP_JLE,     TMS_T_DISP},
    {"JEQ",     TMS_OP_JEQ,     TMS_T_DISP},
    {"JHE",     TMS_OP_JHE,     TMS_T_DISP},
    {"JGT",     TMS_OP_JGT,     TMS_T_DISP},
    {"JNE",     TMS_OP_JNE,     TMS_T_DISP},
    {"JNC",     TMS_OP_JNC,     TMS_T_DISP},
    {"JOC",     TMS_OP_JOC,     TMS_T_DISP},
    {"JNO",     TMS_OP_JNO,     TMS_T_DISP},
    {"JL",      TMS_OP_JL,      TMS_T_DISP},
    {"JH",      TMS_OP_JH,      TMS_T_DISP},
    {"JOP",     TMS_OP_JOP,     TMS_T_DISP},
    {"SBO",     TMS_OP_SBO,     TMS_T_DISP},
    {"SBZ",     TMS_OP_SBZ,     TMS_T_DISP},
    {"TB",      TMS_OP_TB,      TMS_T_DISP},

    /* Opcode type 4 (10 bits) */
    {"BLWP",    TMS_OP_BLWP,    TMS_T_S},
    {"B",       TMS_OP_B,       TMS_T_S},
    {"X",       TMS_OP_X,       TMS_T_S},
    {"CLR",     TMS_OP_CLR,     TMS_T_S},
    {"NEG",     TMS_OP_NEG,     TMS_T_S},
    {"INV",     TMS_OP_INV,     TMS_T_S},
    {"INC",     TMS_OP_INC,     TMS_T_S},
    {"INCT",    TMS_OP_INCT,    TMS_T_S},
    {"DEC",     TMS_OP_DEC,     TMS_T_S},
    {"DECT",    TMS_OP_DECT,    TMS_T_S},
    {"BL",      TMS_OP_BL,      TMS_T_S},
    {"SWPB",    TMS_OP_SWPB,    TMS_T_S},
    {"SETO",    TMS_OP_SETO,    TMS_T_S},
    {"ABS",     TMS_OP_ABS,     TMS_T_S},

    /* Opcode type 5 (11 bits) */
    {"LI",      TMS_OP_LI,      TMS_T_WI},
    {"AI",      TMS_OP_AI,      TMS_T_WI},
    {"ANDI",    TMS_OP_ANDI,    TMS_T_WI},
    {"ORI",     TMS_OP_ORI,     TMS_T_WI},
    {"CI",      TMS_OP_CI,      TMS_T_WI},
    {"STWP",    TMS_OP_STWP,    TMS_T_W},
    {"STST",    TMS_OP_STST,    TMS_T_W},
    {"LWPI",    TMS_OP_LWPI,    TMS_T_I},
    {"LIMI",    TMS_OP_LIMI,    TMS_T_I},
    {"IDLE",    TMS_OP_IDLE,    TMS_T_NONE},
    {"RSET",    TMS_OP_RSET,    TMS_T_NONE},
    {"RTWP",    TMS_OP_RTWP,    TMS_T_NONE},
    {"CKON",    TMS_OP_CKON,    TMS_T_NONE},
    {"CKOF",    TMS_OP_CKOF,    TMS_T_NONE},
    {"LREX",    TMS_OP_LREX,    TMS_T_NONE},

    /* Terminator for the array */
    {0, 0, 0}
};

uint16_t tms9900_extract_opcode(uint16_t insn)
{
    if ((insn & TMS_OP1_MASK) >= 0x4000) {
        return insn & TMS_OP1_MASK;
    } else if ((insn & TMS_OP2_MASK) >= 0x2000) {
        return insn & TMS_OP2_MASK;
    } else if ((insn & TMS_OP3_MASK) >= 0x0800) {
        return insn & TMS_OP3_MASK;
    } else if ((insn & TMS_OP4_MASK) >= 0x0400) {
        return insn & TMS_OP4_MASK;
    } else {
        return insn & TMS_OP5_MASK;
    }
}

uint16_t tms9900_get_opcode_mask(uint16_t insn)
{
    if ((insn & TMS_OP1_MASK) >= 0x4000) {
        return TMS_OP1_MASK;
    } else if ((insn & TMS_OP2_MASK) >= 0x2000) {
        return TMS_OP2_MASK;
    } else if ((insn & TMS_OP3_MASK) >= 0x0800) {
        return TMS_OP3_MASK;
    } else if ((insn & TMS_OP4_MASK) >= 0x0400) {
        return TMS_OP4_MASK;
    } else {
        return TMS_OP5_MASK;
    }
}

const tms9900_opcode_info_t *tms9900_find_opcode(uint16_t insn)
{
    const tms9900_opcode_info_t *info;
    insn = tms9900_extract_opcode(insn);
    for (info = tms9900_opcodes; info->name != 0; ++info) {
        if (info->opcode == insn ) {
            return info;
        }
    }
    return 0;
}

static void tms9900_format_src
    (char *buf, size_t size, uint16_t words[3], unsigned *num)
{
    switch (words[0] & TMS_F_TS) {
    case TMS_TS_WR:
        snprintf(buf, size, "R%u", words[0] & TMS_F_S);
        break;

    case TMS_TS_INDIRECT:
        snprintf(buf, size, "*R%u", words[0] & TMS_F_S);
        break;

    case TMS_TS_INDEXED:
        if ((words[0] & TMS_F_S) == 0) {
            snprintf(buf, size, "@>%04X", words[1]);
        } else {
            snprintf(buf, size, "@>%04X(R%u)", words[1], words[0] & TMS_F_S);
        }
        ++(*num);
        break;

    case TMS_TS_IND_INC:
        snprintf(buf, size, "*R%u+", words[0] & TMS_F_S);
        break;

    default:
        buf[0] = '\0';
        break;
    }
}

static void tms9900_format_dst
    (char *buf, size_t size, uint16_t words[3], unsigned *num)
{
    switch (words[0] & TMS_F_TD) {
    case TMS_TD_WR:
        snprintf(buf, size, "R%u", (words[0] & TMS_F_D) >> 6);
        break;

    case TMS_TD_INDIRECT:
        snprintf(buf, size, "*R%d", (words[0] & TMS_F_D) >> 6);
        break;

    case TMS_TD_INDEXED:
        if ((words[0] & TMS_F_D) == 0) {
            snprintf(buf, size, "@>%04X", words[1]);
        } else {
            snprintf(buf, size, "@>%04X(R%u)",
                     words[1], (words[0] & TMS_F_D) >> 6);
        }
        ++(*num);
        break;

    case TMS_TD_IND_INC:
        snprintf(buf, size, "*R%u+", (words[0] & TMS_F_D) >> 6);
        break;

    default:
        buf[0] = '\0';
        break;
    }
}

unsigned tms9900_disassemble
    (char *buf, size_t size, uint16_t address, uint16_t words[3])
{
    const tms9900_opcode_info_t *info = tms9900_find_opcode(words[0]);
    char src[32];
    char dst[32];
    unsigned num = 1;
    const char *name;
    int32_t disp;
    if (!info) {
        /* Not a legal instruction, so turn it into a DATA pseudo-opcode */
        snprintf(buf, size, "%04X: DATA >%04X", address, words[0]);
        return num;
    }
    name = info->name;
    switch (info->operand_types) {
    case TMS_T_DUAL_SD:
        /* Source and destination both have addressing modes */
        tms9900_format_src(src, sizeof(src), words, &num);
        tms9900_format_dst(dst, sizeof(dst), words, &num);
        snprintf(buf, size, "%04X: %-4s %s,%s", address, name, src, dst);
        break;

    case TMS_T_DUAL_S:
        /* Source has addressing modes, destination is always a register */
        tms9900_format_src(src, sizeof(src), words, &num);
        snprintf(buf, size, "%04X: %-4s %s,R%u", address, name, src,
                 (words[0] & TMS_F_D) >> 6);
        break;

    case TMS_T_S:
        /* Single operand instruction */
        tms9900_format_src(src, sizeof(src), words, &num);
        snprintf(buf, size, "%04X: %-4s %s", address, name, src);
        break;

    case TMS_T_CS:
        /* Source with addressing modes plus a bit count */
        tms9900_format_src(src, sizeof(src), words, &num);
        snprintf(buf, size, "%04X: %-4s %s,%u", address, name, src,
                 (words[0] & TMS_F_C1) >> 6);
        break;

    case TMS_T_DISP:
        /* Signed 8-bit displacement */
        disp = ((int32_t)(int8_t)(words[0])) * 2;
        disp += address;
        disp += 2;
        disp &= 0xFFFE;
        snprintf(buf, size, "%04X: %-4s >%04X", address, name, (unsigned)disp);
        break;

    case TMS_T_CW:
        /* Working register and a bit count */
        snprintf(buf, size, "%04X: %-4s R%u,%u", address, name,
                 (words[0] & TMS_F_W), (words[0] & TMS_F_C2) >> 4);
        break;

    case TMS_T_WI:
        /* Working register and immediate */
        snprintf(buf, size, "%04X: %-4s R%u,>%04X", address, name,
                 (words[0] & TMS_F_W), words[1]);
        ++num;
        break;

    case TMS_T_I:
        /* Immediate only */
        snprintf(buf, size, "%04X: %-4s >%04X", address, name, words[1]);
        ++num;
        break;

    case TMS_T_W:
        /* Working register only */
        snprintf(buf, size, "%04X: %-4s R%u", address, name,
                 (words[0] & TMS_F_W));
        break;

    case TMS_T_NONE:
    default:
        /* Opcode only, no operands */
        snprintf(buf, size, "%04X: %-4s", address, name);
        break;
    }
    return num;
}
