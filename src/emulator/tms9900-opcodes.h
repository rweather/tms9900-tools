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

#ifndef TMS9900_OPCODES_H
#define TMS9900_OPCODES_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Status register bits */
#define TMS_ST0         0x8000  /**< Logical greater than */
#define TMS_ST1         0x4000  /**< Arithmetic greater than */
#define TMS_ST2         0x2000  /**< Equal */
#define TMS_ST3         0x1000  /**< Carry */
#define TMS_ST4         0x0800  /**< Overflow */
#define TMS_ST5         0x0400  /**< Parity */
#define TMS_ST6         0x0200  /**< XOP instruction executed */
#define TMS_ST_INT_MASK 0x0004  /**< Mask for interrupt bits */

/* Masks for the fields in an instruction */
#define TMS_F_OP1       0xF000  /**< Opcode type 1 (4 bits) */
#define TMS_F_OP2       0xFC00  /**< Opcode type 2 (6 bits) */
#define TMS_F_OP3       0xFF00  /**< Opcode type 3 (8 bits) */
#define TMS_F_OP4       0xFFC0  /**< Opcode type 4 (10 bits) */
#define TMS_F_OP5       0xFFE0  /**< Opcode type 5 (11 bits) */
#define TMS_F_B         0x1000  /**< Byte (1) vs word (0) flag */
#define TMS_F_S         0x000F  /**< Source working register */
#define TMS_F_W         0x000F  /**< Working register */
#define TMS_F_TS        0x0030  /**< Source addressing mode */
#define TMS_F_D         0x03C0  /**< Destination working register */
#define TMS_F_TD        0x0C00  /**< Destination addressing mode */
#define TMS_F_C1        0x03C0  /**< Bit count, type 1 */
#define TMS_F_C2        0x00F0  /**< Bit count, type 2 */
#define TMS_F_DISP      0x00FF  /**< Displacement */

/*
 * Source addressing modes.  Note that indexed mode does double duty.
 * If the source WR is zero, then the addressing mode is symbolic instead
 * (direct memory operand).
 */
#define TMS_TS_WR       0x0000  /**< Workspace register */
#define TMS_TS_INDIRECT 0x0010  /**< Workspace register indirect */
#define TMS_TS_INDEXED  0x0020  /**< Workspace register indexed */
#define TMS_TS_IND_INC  0x0030  /**< WR indirect with increment */

/*
 * Destination addressing modes.  Note that indexed mode does double duty.
 * If the destination WR is zero, then the addressing mode is symbolic instead
 * (direct memory operand).
 */
#define TMS_TD_WR       0x0000  /**< Workspace register */
#define TMS_TD_INDIRECT 0x0400  /**< Workspace register indirect */
#define TMS_TD_INDEXED  0x0800  /**< Workspace register indexed */
#define TMS_TD_IND_INC  0x0C00  /**< WR indirect with increment */

/* Opcode type 1 (4 bits) */
#define TMS_OP1_MASK    0xF000  /**< Mask for opcode type 1 */
#define TMS_OP_SZC      0x4000  /**< Set zeroes corresponding words (AND-NOT) */
#define TMS_OP_SZCB     0x5000  /**< Set zeroes corresponding bytes (AND-NOT) */
#define TMS_OP_S        0x6000  /**< Subtract words */
#define TMS_OP_SB       0x7000  /**< Subtract bytes */
#define TMS_OP_C        0x8000  /**< Compare words */
#define TMS_OP_CB       0x9000  /**< Compare bytes */
#define TMS_OP_A        0xA000  /**< Add words */
#define TMS_OP_AB       0xB000  /**< Add bytes */
#define TMS_OP_MOV      0xC000  /**< Move words */
#define TMS_OP_MOVB     0xD000  /**< Move bytes */
#define TMS_OP_SOC      0xE000  /**< Set ones corresponding words (OR) */
#define TMS_OP_SOCB     0xF000  /**< Set ones corresponding bytes (OR) */

/* Opcode type 2 (6 bits) */
#define TMS_OP2_MASK    0xFC00  /**< Mask for opcode type 2 */
#define TMS_OP_COC      0x2000  /**< Compare ones (bit test for 1's) */
#define TMS_OP_CZC      0x2400  /**< Compare zeroes (bit test for 0's) */
#define TMS_OP_XOR      0x2800  /**< Exclusive OR */
#define TMS_OP_XOP      0x2C00  /**< Extended operation */
#define TMS_OP_LDCR     0x3000  /**< Load communications register */
#define TMS_OP_STCR     0x3400  /**< Store communications register */
#define TMS_OP_MPY      0x3800  /**< Multiply */
#define TMS_OP_DIV      0x3C00  /**< Divide */

/* Opcode type 3 (8 bits) */
#define TMS_OP3_MASK    0xFF00  /**< Mask for opcode type 3 */
#define TMS_OP_SRA      0x0800  /**< Shift right arithmetic */
#define TMS_OP_SRL      0x0900  /**< Shift right logical */
#define TMS_OP_SLA      0x0A00  /**< Shift left arithmetic */
#define TMS_OP_SRC      0x0B00  /**< Shift right circular */
#define TMS_OP_JMP      0x1000  /**< Jump unconditional */
#define TMS_OP_JLT      0x1100  /**< Jump less than */
#define TMS_OP_JLE      0x1200  /**< Jump low or equal */
#define TMS_OP_JEQ      0x1300  /**< Jump equal */
#define TMS_OP_JHE      0x1400  /**< Jump high or equal */
#define TMS_OP_JGT      0x1500  /**< Jump greater than */
#define TMS_OP_JNE      0x1600  /**< Jump not equal */
#define TMS_OP_JNC      0x1700  /**< Jump no carry */
#define TMS_OP_JOC      0x1800  /**< Jump on carry */
#define TMS_OP_JNO      0x1900  /**< Jump no overflow */
#define TMS_OP_JL       0x1A00  /**< Jump low */
#define TMS_OP_JH       0x1B00  /**< Jump high */
#define TMS_OP_JOP      0x1C00  /**< Jump odd parity */
#define TMS_OP_SBO      0x1D00  /**< Set CRU output bit to one */
#define TMS_OP_SBZ      0x1E00  /**< Set CRU output bit to zero */
#define TMS_OP_TB       0x1F00  /**< Test CRU input bit */

/* Opcode type 4 (10 bits) */
#define TMS_OP4_MASK    0xFFC0  /**< Mask for opcode type 4 */
#define TMS_OP_BLWP     0x0400  /**< Branch and load workspace pointer */
#define TMS_OP_B        0x0440  /**< Branch */
#define TMS_OP_X        0x0480  /**< Execute */
#define TMS_OP_CLR      0x04C0  /**< Clear to zero */
#define TMS_OP_NEG      0x0500  /**< Negate */
#define TMS_OP_INV      0x0540  /**< Invert */
#define TMS_OP_INC      0x0580  /**< Increment by 1 */
#define TMS_OP_INCT     0x05C0  /**< Increment by 2 */
#define TMS_OP_DEC      0x0600  /**< Decrement by 1 */
#define TMS_OP_DECT     0x0640  /**< Decrement by 2 */
#define TMS_OP_BL       0x0680  /**< Branch and link */
#define TMS_OP_SWPB     0x06C0  /**< Swap bytes */
#define TMS_OP_SETO     0x0700  /**< Set to ones */
#define TMS_OP_ABS      0x0740  /**< Absolute value */

/* Opcode type 5 (11 bits) */
#define TMS_OP5_MASK    0xFFE0  /**< Mask for opcode type 5 */
#define TMS_OP_LI       0x0200  /**< Load immediate */
#define TMS_OP_AI       0x0220  /**< Add immediate */
#define TMS_OP_ANDI     0x0240  /**< AND immediate */
#define TMS_OP_ORI      0x0260  /**< OR immediate */
#define TMS_OP_CI       0x0280  /**< Compare immediate */
#define TMS_OP_STWP     0x02A0  /**< Store workspace pointer */
#define TMS_OP_STST     0x02C0  /**< Store status register */
#define TMS_OP_LWPI     0x02E0  /**< Load workspace pointer immediate */
#define TMS_OP_LIMI     0x0300  /**< Load interrupt mask */
#define TMS_OP_IDLE     0x0340  /**< Idle */
#define TMS_OP_RSET     0x0360  /**< Reset */
#define TMS_OP_RTWP     0x0380  /**< Return workspace pointer */
#define TMS_OP_CKON     0x03A0  /**< User-defined instruction */
#define TMS_OP_CKOF     0x03C0  /**< User-defined instruction */
#define TMS_OP_LREX     0x03E0  /**< User-defined instruction */

/* Types of instruction operand encodings */
#define TMS_T_DUAL_SD   0       /**< Address modes for both source and dest */
#define TMS_T_DUAL_S    1       /**< Dual but no address modes for dest */
#define TMS_T_S         2       /**< Single source operand */
#define TMS_T_CS        3       /**< Single source operand and bit count */
#define TMS_T_DISP      4       /**< Displacement field */
#define TMS_T_CW        5       /**< Count and workspace register */
#define TMS_T_WI        6       /**< Workspace register and immediate */
#define TMS_T_I         7       /**< Immediate only */
#define TMS_T_W         8       /**< Workspace register only */
#define TMS_T_NONE      9       /**< No operands */

/**
 * @brief Information about a TMS9900 opcode.
 */
typedef struct
{
    const char *name;           /**< Name of the opcode */
    uint16_t opcode;            /**< Opcode value */
    uint16_t operand_types;     /**< Types of operands that are present */

} tms9900_opcode_info_t;

/**
 * @brief Table of all opcodes.
 */
extern tms9900_opcode_info_t const tms9900_opcodes[];

/**
 * @brief Extracts just the opcode from an instruction word.
 *
 * @param[in] insn The instruction word.
 *
 * @return The opcode part of the instruction word with all operand
 * bits masked off.
 */
uint16_t tms9900_extract_opcode(uint16_t insn);

/**
 * @brief Gets the mask to use to extract the opcode from an instruction word.
 *
 * @param[in] insn The instruction word.
 *
 * @return The mask.
 */
uint16_t tms9900_get_opcode_mask(uint16_t insn);

/**
 * @brief Finds the meta-information about the opcode in an instruction.
 *
 * @param[in] insn The instruction word.
 *
 * @return The meta-information or NULL if the opcode is invalid.
 */
const tms9900_opcode_info_t *tms9900_find_opcode(uint16_t insn);

/**
 * @brief Disassemble an instruction into a supplied buffer.
 *
 * @param[out] buf The buffer that will contain the disassembled data on exit.
 * @param[in] size Size of the buffer.
 * @param[in] address Address of the instruction in memory.
 * @param[in] words The next three words starting at @a address.
 *
 * @return 1, 2, or 3 indicating the number of words that were consumed
 * from @a words.  This is the size of the instruction in memory.
 */
unsigned tms9900_disassemble
    (char *buf, size_t size, uint16_t address, uint16_t words[3]);

#ifdef __cplusplus
}
#endif

#endif
