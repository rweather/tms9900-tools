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

#include "tms9900-state.h"
#include <stdio.h>

/**
 * @brief Credit clock cycles for execution of the current instruction.
 *
 * @param[in] c Base number of clock cycles for executing the instruction.
 * @param[in] m Number of memory accesses during execution.
 */
#define CYCLE(c, m) (state->cycle_counter += (c) + (m) * state->wait_states)

// Extract individual status bits for testing.
#define ST0 ((state->ST & TMS_ST0) != 0)    /**< Logical greater than */
#define ST1 ((state->ST & TMS_ST1) != 0)    /**< Arithmetic greater than */
#define ST2 ((state->ST & TMS_ST2) != 0)    /**< Equal */
#define ST3 ((state->ST & TMS_ST3) != 0)    /**< Carry */
#define ST4 ((state->ST & TMS_ST4) != 0)    /**< Overflow */
#define ST5 ((state->ST & TMS_ST5) != 0)    /**< Parity */
#define ST6 ((state->ST & TMS_ST6) != 0)    /**< XOR instruction executed */

// Set individual status bits.
#define SET_STATUS(mask, value) \
    do { \
        if ((value)) { \
            state->ST |= (mask); \
        } else { \
            state->ST &= ~(mask); \
        } \
    } while (0)
#define SET_ST0(value) SET_STATUS(TMS_ST0, (value))
#define SET_ST1(value) SET_STATUS(TMS_ST1, (value))
#define SET_ST2(value) SET_STATUS(TMS_ST2, (value))
#define SET_ST3(value) SET_STATUS(TMS_ST3, (value))
#define SET_ST4(value) SET_STATUS(TMS_ST4, (value))
#define SET_ST5(value) SET_STATUS(TMS_ST5, (value))
#define SET_ST6(value) SET_STATUS(TMS_ST6, (value))

/**
 * @brief Handle a conditional jump instruction.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] insn The jump instruction, including the displacement.
 * @param[in] cond Non-zero if the condition is true.
 */
static void tms9900_jump(tms9900_state_t *state, tms9900_word_t insn, int cond)
{
    if (cond) {
        CYCLE(10, 1);
        state->PC += ((int16_t)(int8_t)(insn & 0xFF)) * 2;
    } else {
        CYCLE(8, 1);
    }
}

/**
 * @brief Set ST0, ST1, and ST2 based on a result word.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] value The result word value.
 */
static void tms9900_set_ST012
    (tms9900_state_t *state, tms9900_word_t value)
{
    /* Logical greater than */
    SET_ST0(value != 0);

    /* Arithmetic greater than */
    SET_ST1(value != 0 && (value & 0x8000U) == 0);

    /* Equal */
    SET_ST2(value == 0);
}
#define SET_ST012(value) tms9900_set_ST012(state, (value))

/** Odd parity values for all 256 byte values */
static unsigned char const tms9900_parity[256] = {
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 1, 1, 0,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 1, 1, 0,
    0, 1, 1, 0, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 1, 1, 0,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1,
    1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 1, 1, 0,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0
};

/**
 * @brief Set ST0, ST1, ST2, and ST5 based on a result byte.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] value The result byte value.
 */
static void tms9900_set_ST0125
    (tms9900_state_t *state, tms9900_byte_t value)
{
    /* Logical greater than */
    SET_ST0(value != 0);

    /* Arithmetic greater than */
    SET_ST1(value != 0 && (value & 0x80U) == 0);

    /* Equal */
    SET_ST2(value == 0);

    /* Parity */
    SET_ST5(tms9900_parity[value]);
}
#define SET_ST0125(value) tms9900_set_ST0125(state, (value))

/**
 * @brief Gets a source address based on the S and TS fields of an instruction.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] insn The instruction to get the S and TS fields.
 * @param[in] byte_access Non-zero for byte accesses, zero for word accesses.
 *
 * @return The source address.
 */
static tms9900_word_t tms9900_get_src_address
    (tms9900_state_t *state, tms9900_word_t insn, int byte_access)
{
    tms9900_word_t reg = insn & TMS_F_S;
    tms9900_word_t arg;
    switch (insn & TMS_F_TS) {
    case TMS_TS_WR:
        return state->WP + reg * 2;

    case TMS_TS_INDIRECT:
        CYCLE(4, 1);
        return tms9900_read_word(state, state->WP + reg * 2);

    case TMS_TS_INDEXED:
        arg = tms9900_read_word(state, state->PC);
        state->PC += 2;
        if (reg == 0) {
            CYCLE(8, 1);
            return arg;
        } else {
            CYCLE(8, 2);
            return arg + tms9900_read_word(state, state->WP + reg * 2);
        }

    case TMS_TS_IND_INC:
        arg = tms9900_read_word(state, state->WP + reg * 2);
        if (byte_access) {
            CYCLE(6, 2);
            tms9900_write_word(state, state->WP + reg * 2, arg + 1);
        } else {
            CYCLE(8, 2);
            tms9900_write_word(state, state->WP + reg * 2, arg + 2);
        }
        return arg;
    }
    return 0;
}
#define S_TS_READ() \
    do { \
        src_addr = tms9900_get_src_address(state, insn, 0); \
        src_value = tms9900_read_word(state, src_addr); \
    } while (0)
#define S_TS_READ_B() \
    do { \
        src_addr = tms9900_get_src_address(state, insn, 1); \
        src_value = tms9900_read_byte(state, src_addr); \
    } while (0)

/**
 * @brief Gets a destination address based on the D and TD fields
 * of an instruction.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] insn The instruction to get the D and TD fields.
 * @param[in] byte_access Non-zero for byte accesses, zero for word accesses.
 *
 * @return The destination address.
 */
static tms9900_word_t tms9900_get_dest_address
    (tms9900_state_t *state, tms9900_word_t insn, int byte_access)
{
    /* Shift the D and TD bits down and do the same as the source */
    return tms9900_get_src_address(state, insn >> 6, byte_access);
}
#define D_TD_READ() \
    do { \
        dest_addr = tms9900_get_dest_address(state, insn, 0); \
        dest_value = tms9900_read_word(state, dest_addr); \
    } while (0)
#define D_TD_READ_B() \
    do { \
        dest_addr = tms9900_get_dest_address(state, insn, 1); \
        dest_value = tms9900_read_byte(state, dest_addr); \
    } while (0)
#define D_TD_RESOLVE() \
    do { \
        dest_addr = tms9900_get_dest_address(state, insn, 0); \
    } while (0)
#define D_TD_RESOLVE_B() \
    do { \
        dest_addr = tms9900_get_dest_address(state, insn, 1); \
    } while (0)
#define D_READ() \
    do { \
        dest_addr = tms9900_get_dest_address(state, insn & TMS_F_D, 0); \
        dest_value = tms9900_read_word(state, dest_addr); \
    } while (0)
#define D_READ_B() \
    do { \
        dest_addr = tms9900_get_dest_address(state, insn & TMS_F_D, 1); \
        dest_value = tms9900_read_byte(state, dest_addr); \
    } while (0)
#define D_RESOLVE() \
    do { \
        dest_addr = tms9900_get_dest_address(state, insn & TMS_F_D, 0); \
    } while (0)
#define D_RESOLVE_B() \
    do { \
        dest_addr = tms9900_get_dest_address(state, insn & TMS_F_D, 1); \
    } while (0)
#define D_WRITE()   tms9900_write_word(state, dest_addr, dest_value)
#define D_WRITE_B() tms9900_write_byte(state, dest_addr, dest_value)
#define S_WRITE()   tms9900_write_word(state, src_addr, src_value)

/**
 * @brief Adds two word values and sets the status flags based on the result.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] dest Word value from the destination address.
 * @param[in] src Word value from the source address.
 *
 * @return The sum of the two values.
 */
static tms9900_word_t tms9900_add_words
    (tms9900_state_t *state, tms9900_word_t dest, tms9900_word_t src)
{
    int32_t sum = ((int32_t)dest) + src;
    SET_ST3(sum > 0xFFFF);
    SET_ST4(((dest ^ src) & 0x8000) == 0 && ((dest ^ sum) & 0x8000) != 0);
    dest = (tms9900_word_t)sum;
    SET_ST012(dest);
    return dest;
}

/**
 * @brief Adds two byte values and sets the status flags based on the result.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] dest Byte value from the destination address.
 * @param[in] src Byte value from the source address.
 *
 * @return The sum of the two values.
 */
static tms9900_word_t tms9900_add_bytes
    (tms9900_state_t *state, tms9900_word_t dest, tms9900_word_t src)
{
    int32_t sum = ((int32_t)dest) + src;
    SET_ST3(sum > 0xFF);
    SET_ST4(((dest ^ src) & 0x80) == 0 && ((dest ^ sum) & 0x80) != 0);
    dest = (tms9900_byte_t)sum;
    SET_ST0125(dest);
    return dest;
}

/**
 * @brief Subtracts two word values and sets the status flags
 * based on the result.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] dest Word value from the destination address.
 * @param[in] src Word value from the source address.
 *
 * @return The difference of the two values.
 */
static tms9900_word_t tms9900_sub_words
    (tms9900_state_t *state, tms9900_word_t dest, tms9900_word_t src)
{
    int32_t diff = ((int32_t)dest) - src;
    SET_ST3(diff >= 0);
    SET_ST4(((dest ^ src) & 0x8000) != 0 && ((dest ^ diff) & 0x8000) != 0);
    dest = (tms9900_word_t)diff;
    SET_ST012(dest);
    return dest;
}

/**
 * @brief Subtracts two byte values and sets the status flags
 * based on the result.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] dest Byte value from the destination address.
 * @param[in] src Byte value from the source address.
 *
 * @return The difference of the two values.
 */
static tms9900_word_t tms9900_sub_bytes
    (tms9900_state_t *state, tms9900_word_t dest, tms9900_word_t src)
{
    int32_t diff = ((int32_t)dest) - src;
    SET_ST3(diff >= 0);
    SET_ST4(((dest ^ src) & 0x80) != 0 && ((dest ^ diff) & 0x80) != 0);
    dest = (tms9900_byte_t)diff;
    SET_ST0125(dest);
    return dest;
}

/**
 * @brief Gets the shift count for a SLA, SRA, SRC, or SRL instruction.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] insn The instruction word.
 *
 * @return The shift count.
 */
static tms9900_word_t tms9900_get_shift_count
    (tms9900_state_t *state, tms9900_word_t insn)
{
    tms9900_word_t shift = (insn & TMS_F_C2) >> 4;
    if (shift == 0) {
        /* Use R0 as the shift count instead */
        shift = tms9900_read_word(state, state->WP) & 0x000F;
        if (shift == 0) {
            /* A shift count of 0 means "shift by 16 bits" */
            CYCLE(52, 4);
            shift = 16;
        } else {
            CYCLE(20 + shift * 2, 4);
        }
    } else {
        CYCLE(12 + shift * 2, 3);
    }
    return shift;
}

/**
 * @brief Compares two words and sets the status bits accordingly.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] src The source word value.
 * @param[in] dest The destination word value.
 */
static void tms9900_compare_words
    (tms9900_state_t *state, tms9900_word_t src, tms9900_word_t dest)
{
    tms9900_word_t diff = dest - src;

    /* Logical greater than */
    if ((src & 0x8000) != 0 && (dest & 0x8000) == 0) {
        SET_ST0(1);
    } else if (((src ^ dest) & 0x8000) == 0 && (diff & 0x8000) != 0) {
        SET_ST0(1);
    } else {
        SET_ST0(0);
    }

    /* Arithmetic greater than */
    if ((src & 0x8000) == 0 && (dest & 0x8000) != 0) {
        SET_ST1(1);
    } else if (((src ^ dest) & 0x8000) == 0 && (diff & 0x8000) != 0) {
        SET_ST1(1);
    } else {
        SET_ST1(0);
    }

    /* Equal */
    SET_ST2(src == dest);
}

/**
 * @brief Compares two bytes and sets the status bits accordingly.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] src The source byte value.
 * @param[in] dest The destination byte value.
 */
static void tms9900_compare_bytes
    (tms9900_state_t *state, tms9900_byte_t src, tms9900_byte_t dest)
{
    tms9900_byte_t diff = dest - src;

    /* Logical greater than */
    if ((src & 0x80) != 0 && (dest & 0x80) == 0) {
        SET_ST0(1);
    } else if (((src ^ dest) & 0x80) == 0 && (diff & 0x80) != 0) {
        SET_ST0(1);
    } else {
        SET_ST0(0);
    }

    /* Arithmetic greater than */
    if ((src & 0x80) == 0 && (dest & 0x80) != 0) {
        SET_ST1(1);
    } else if (((src ^ dest) & 0x80) == 0 && (diff & 0x80) != 0) {
        SET_ST1(1);
    } else {
        SET_ST1(0);
    }

    /* Equal */
    SET_ST2(src == dest);

    /* Parity */
    SET_ST5(tms9900_parity[src]);
}

/**
 * @brief Executes a single instruction, optionally in a nested context.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] address Address to fetch the instruction from.
 * @param[in] nested Non-zero if the instruction is nested by an
 * "X" instruction.
 */
static void tms9900_exec_instruction
    (tms9900_state_t *state, tms9900_word_t address, int nested)
{
    tms9900_word_t insn;
    tms9900_word_t src_addr;
    tms9900_word_t src_value;
    tms9900_word_t dest_addr;
    tms9900_word_t dest_value;
    uint32_t dword;

    /* Fetch the next instruction word */
    insn = tms9900_read_word(state, address);

    /* Dump the registers and disassemble the instruction if debug mode is on */
    if (state->debug_mode) {
        uint16_t words[3];
        char buffer[64];
        unsigned reg;
        printf("     ");
        for (reg = 0; reg < 8; ++reg) {
            printf(" R%02d=%04X", reg, tms9900_read_register(state, reg));
        }
        printf("\r\n     ");
        for (reg = 8; reg < 16; ++reg) {
            printf(" R%02d=%04X", reg, tms9900_read_register(state, reg));
        }
        printf("\r\n");
        words[0] = insn;
        if (nested) {
            /* Nested instructions inside "X" pick up operands from the
             * original PC location of the "X" instruction. */
            words[1] = tms9900_read_word(state, state->PC);
            words[2] = tms9900_read_word(state, state->PC + 2);
        } else {
            words[1] = tms9900_read_word(state, state->PC + 2);
            words[2] = tms9900_read_word(state, state->PC + 4);
        }
        tms9900_disassemble(buffer, sizeof(buffer), address, words);
        printf("%-34sWP=%04X  ST=%04X\r\n", buffer, state->WP, state->ST);
    }

    /* Advance the PC past the instruction word */
    if (!nested) {
        state->PC += 2;
    }

    /* Dispatch the instruction based on its opcode */
    switch (tms9900_extract_opcode(insn)) {
    /* Opcode type 1 (4 bits) */
    case TMS_OP_SZC:
        /* Set zeroes corresponding word: dst = ~src AND dst */
        CYCLE(14, 4);
        S_TS_READ();
        D_TD_READ();
        dest_value &= ~src_value;
        D_WRITE();
        SET_ST012(dest_value);
        break;

    case TMS_OP_SZCB:
        /* Set zeroes corresponding byte: dst = ~src AND dst */
        CYCLE(14, 4);
        S_TS_READ_B();
        D_TD_READ_B();
        dest_value &= ~src_value;
        D_WRITE_B();
        SET_ST0125(dest_value);
        break;

    case TMS_OP_S:
        /* Subtract words */
        CYCLE(14, 4);
        S_TS_READ();
        D_TD_READ();
        dest_value = tms9900_sub_words(state, dest_value, src_value);
        D_WRITE();
        break;

    case TMS_OP_SB:
        /* Subtract bytes */
        CYCLE(14, 4);
        S_TS_READ_B();
        D_TD_READ_B();
        dest_value = tms9900_sub_bytes(state, dest_value, src_value);
        D_WRITE_B();
        break;

    case TMS_OP_C:
        /* Compare words */
        CYCLE(14, 3);
        S_TS_READ();
        D_TD_READ();
        tms9900_compare_words(state, src_value, dest_value);
        break;

    case TMS_OP_CB:
        /* Compare bytes */
        CYCLE(14, 3);
        S_TS_READ_B();
        D_TD_READ_B();
        tms9900_compare_bytes(state, src_value, dest_value);
        break;

    case TMS_OP_A:
        /* Add words */
        CYCLE(14, 4);
        S_TS_READ();
        D_TD_READ();
        dest_value = tms9900_add_words(state, dest_value, src_value);
        D_WRITE();
        break;

    case TMS_OP_AB:
        /* Add bytes */
        CYCLE(14, 4);
        S_TS_READ_B();
        D_TD_READ_B();
        dest_value = tms9900_add_bytes(state, dest_value, src_value);
        D_WRITE_B();
        break;

    case TMS_OP_MOV:
        /* Move a word from source to destination */
        CYCLE(14, 4);
        S_TS_READ();
        D_TD_RESOLVE();
        dest_value = src_value;
        D_WRITE();
        SET_ST012(dest_value);
        break;

    case TMS_OP_MOVB:
        /* Move a byte from source to destination */
        CYCLE(14, 4);
        S_TS_READ_B();
        D_TD_RESOLVE_B();
        dest_value = src_value;
        D_WRITE_B();
        SET_ST0125(dest_value);
        break;

    case TMS_OP_SOC:
        /* Set ones corresponding word: dst = src OR dst */
        CYCLE(14, 4);
        S_TS_READ();
        D_TD_READ();
        dest_value |= src_value;
        D_WRITE();
        SET_ST012(dest_value);
        break;

    case TMS_OP_SOCB:
        /* Set ones corresponding byte: dst = src OR dst */
        CYCLE(14, 4);
        S_TS_READ_B();
        D_TD_READ_B();
        dest_value |= src_value;
        D_WRITE_B();
        SET_ST0125(dest_value);
        break;

    /* Opcode type 2 (6 bits) */
    case TMS_OP_COC:
        /* Compare ones corresponding */
        CYCLE(14, 3);
        S_TS_READ();
        D_READ();
        SET_ST2((dest_value & src_value) == src_value);
        break;

    case TMS_OP_CZC:
        /* Compare zeroes corresponding */
        CYCLE(14, 3);
        S_TS_READ();
        D_READ();
        SET_ST2((dest_value & src_value) == 0);
        break;

    case TMS_OP_XOR:
        /* Exclusive OR */
        CYCLE(14, 4);
        S_TS_READ();
        D_READ();
        dest_value ^= src_value;
        D_WRITE();
        SET_ST012(dest_value);
        break;

    case TMS_OP_XOP:
        /* Extended operation */
        CYCLE(36, 8);
        src_addr = tms9900_get_src_address(state, insn, 0);
        tms9900_extended_operation(state, (insn & TMS_F_D) >> 6, src_addr);
        break;

    case TMS_OP_LDCR:
        /* Not implemented yet */
        CYCLE(52, 3);
        tms9900_get_src_address(state, insn, 0);
        break;

    case TMS_OP_STCR:
        /* Not implemented yet */
        CYCLE(60, 4);
        src_addr = tms9900_get_src_address(state, insn, 0);
        tms9900_write_word(state, src_addr, 0);
        break;

    case TMS_OP_MPY:
        /* Multiply words, does not affect the status bits */
        CYCLE(52, 5);
        S_TS_READ();
        D_READ();
        dword = ((uint32_t)src_value) * dest_value;
        tms9900_write_word(state, dest_addr, (tms9900_word_t)(dword >> 16));
        tms9900_write_word(state, dest_addr + 2, (tms9900_word_t)dword);
        break;

    case TMS_OP_DIV:
        /* Divide words */
        S_TS_READ();
        D_READ();
        if (src_value > dest_value) {
            /* Division may take between 92 and 124 clock cycles depending
             * upon the partial quotient each bit.  Rather than do the
             * division bit by bit, we credit the average number of cycles to
             * amortize the cost across all division operations in the code. */
            CYCLE((92 + 124) / 2, 6);
            dword = ((uint32_t)dest_value) << 16;
            dword |= tms9900_read_word(state, dest_addr + 2);
            tms9900_write_word(state, dest_addr, dword / src_value);
            tms9900_write_word(state, dest_addr + 2, dword % src_value);
            SET_ST4(0);
        } else {
            /* Division by zero, or the quotient will not fit in 16 bits */
            CYCLE(16, 3);
            SET_ST4(1);
        }
        break;

    /* Opcode type 3 (8 bits) */
    case TMS_OP_SRA:
        /* Shift right arithmetic */
        src_addr = tms9900_get_src_address(state, insn & TMS_F_W, 0);
        src_value = tms9900_read_word(state, src_addr);
        dest_value = tms9900_get_shift_count(state, insn);
        while (dest_value > 0) {
            /* Carry is set to the last bit that was shifted out */
            SET_ST3((src_value & 0x0001) != 0);

            /* Perform the shift for this bit */
            src_value = (src_value >> 1) | (src_value & 0x8000);
            --dest_value;
        }
        S_WRITE();
        SET_ST012(src_value);
        break;

    case TMS_OP_SRL:
        /* Shift right logical */
        src_addr = tms9900_get_src_address(state, insn & TMS_F_W, 0);
        src_value = tms9900_read_word(state, src_addr);
        dest_value = tms9900_get_shift_count(state, insn);
        while (dest_value > 0) {
            /* Carry is set to the last bit that was shifted out */
            SET_ST3((src_value & 0x0001) != 0);

            /* Perform the shift for this bit */
            src_value >>= 1;
            --dest_value;
        }
        S_WRITE();
        SET_ST012(src_value);
        break;

    case TMS_OP_SLA:
        /* Shift left arithmetic */
        src_addr = tms9900_get_src_address(state, insn & TMS_F_W, 0);
        src_value = tms9900_read_word(state, src_addr);
        dest_value = tms9900_get_shift_count(state, insn);
        SET_ST4(0);
        while (dest_value > 0) {
            /* Carry is set to the last bit that was shifted out */
            SET_ST3((src_value & 0x8000) != 0);

            /* Overflow is set if the MSB changes during the shift */
            if (((src_value ^ (src_value << 1)) & 0x8000) != 0) {
                SET_ST4(1);
            }

            /* Perform the shift for this bit */
            src_value <<= 1;
            --dest_value;
        }
        S_WRITE();
        SET_ST012(src_value);
        break;

    case TMS_OP_SRC:
        /* Shift right circular */
        src_addr = tms9900_get_src_address(state, insn & TMS_F_W, 0);
        src_value = tms9900_read_word(state, src_addr);
        dest_value = tms9900_get_shift_count(state, insn);
        while (dest_value > 0) {
            /* Carry is set to the last bit that was shifted out */
            SET_ST3((src_value & 0x0001) != 0);

            /* Perform the shift for this bit */
            src_value = (src_value >> 1) | (src_value << 15);
            --dest_value;
        }
        S_WRITE();
        SET_ST012(src_value);
        break;

    case TMS_OP_JMP:
        /* Unconditional jump */
        tms9900_jump(state, insn, 1);
        break;

    case TMS_OP_JLT:
        /* Jump if less than */
        tms9900_jump(state, insn, !ST1 && !ST2);
        break;

    case TMS_OP_JLE:
        /* Jump if low or equal */
        tms9900_jump(state, insn, !ST0 || ST2);
        break;

    case TMS_OP_JEQ:
        /* Jump if equal */
        tms9900_jump(state, insn, ST2);
        break;

    case TMS_OP_JHE:
        /* Jump if high or equal */
        tms9900_jump(state, insn, ST0 || ST2);
        break;

    case TMS_OP_JGT:
        /* Jump if greater than */
        tms9900_jump(state, insn, ST1);
        break;

    case TMS_OP_JNE:
        /* Jump if not equal */
        tms9900_jump(state, insn, !ST2);
        break;

    case TMS_OP_JNC:
        /* Jump if no carry */
        tms9900_jump(state, insn, !ST3);
        break;

    case TMS_OP_JOC:
        /* Jump on carry */
        tms9900_jump(state, insn, ST3);
        break;

    case TMS_OP_JNO:
        /* Jump if no overflow */
        tms9900_jump(state, insn, !ST4);
        break;

    case TMS_OP_JL:
        /* Jump if low */
        tms9900_jump(state, insn, !ST0 && !ST2);
        break;

    case TMS_OP_JH:
        /* Jump if high */
        tms9900_jump(state, insn, ST0 && !ST2);
        break;

    case TMS_OP_JOP:
        /* Jump on odd parity */
        tms9900_jump(state, insn, ST5);
        break;

    case TMS_OP_SBO:
    case TMS_OP_SBZ:
        /* Set CRU output bit - ignored */
        CYCLE(12, 2);
        break;

    case TMS_OP_TB:
        /* Test CRU input bit - ignored - act as though it is always zero */
        CYCLE(12, 2);
        SET_ST2(0);
        break;

    /* Opcode type 4 (10 bits) */
    case TMS_OP_BLWP:
        CYCLE(26, 6);
        src_addr = tms9900_get_src_address(state, insn, 0);
        tms9900_switch_to_workspace(state, src_addr, state->ST & 0x000F);
        break;

    case TMS_OP_B:
        /* Branch to a destination */
        CYCLE(8, 2);
        state->PC = tms9900_get_src_address(state, insn, 0) & 0xFFFE;
        break;

    case TMS_OP_X:
        /* Execute the nested instruction at the source address.
         * Only go one level deep with "X" and don't allow recursion. */
        CYCLE(8, 2);
        if (!nested) {
            src_addr = tms9900_get_src_address(state, insn, 0);
            tms9900_exec_instruction(state, src_addr, 1);
        }
        break;

    case TMS_OP_CLR:
        /* Clear operand to zero */
        CYCLE(10, 3);
        src_addr = tms9900_get_src_address(state, insn, 0);
        tms9900_write_word(state, src_addr, 0);
        break;

    case TMS_OP_NEG:
        /* Negate the operand */
        CYCLE(12, 3);
        S_TS_READ();
        SET_ST4(src_value == 0x8000); /* Overflow for negating -32768 */
        src_value = -src_value;
        S_WRITE();
        SET_ST012(src_value);
        break;

    case TMS_OP_INV:
        /* Invert the bits in the operand */
        CYCLE(10, 3);
        S_TS_READ();
        src_value = ~src_value;
        S_WRITE();
        SET_ST012(src_value);
        break;

    case TMS_OP_INC:
        /* Increment word by 1 */
        CYCLE(10, 3);
        S_TS_READ();
        src_value = tms9900_add_words(state, src_value, 1);
        S_WRITE();
        break;

    case TMS_OP_INCT:
        /* Increment word by 2 */
        CYCLE(10, 3);
        S_TS_READ();
        src_value = tms9900_add_words(state, src_value, 2);
        S_WRITE();
        break;

    case TMS_OP_DEC:
        /* Decrement word by 1 */
        CYCLE(10, 3);
        S_TS_READ();
        src_value = tms9900_sub_words(state, src_value, 1);
        S_WRITE();
        break;

    case TMS_OP_DECT:
        /* Decrement word by 2 */
        CYCLE(10, 3);
        S_TS_READ();
        src_value = tms9900_sub_words(state, src_value, 2);
        S_WRITE();
        break;

    case TMS_OP_BL:
        /* Branch and link */
        CYCLE(12, 3);
        src_addr = tms9900_get_src_address(state, insn, 0);
        tms9900_write_register(state, 11, state->PC);
        state->PC = src_addr & 0xFFFE;
        break;

    case TMS_OP_SWPB:
        /* Swap the bytes in the operand */
        CYCLE(10, 3);
        S_TS_READ();
        src_value = (src_value >> 8) | (src_value << 8);
        S_WRITE();
        break;

    case TMS_OP_SETO:
        /* Set all operand bits to one */
        CYCLE(10, 3);
        src_addr = tms9900_get_src_address(state, insn, 0);
        tms9900_write_word(state, src_addr, 0xFFFF);
        break;

    case TMS_OP_ABS:
        /* Absolute value of the operand */
        CYCLE(12, 3);
        S_TS_READ();
        SET_ST012(src_value); /* Status flags are based on the input value */
        SET_ST4(src_value == 0x8000); /* Overflow for abs of -32768 */
        if ((src_value & 0x8000) != 0) {
            CYCLE(14, 3);
            src_value = -src_value;
        } else {
            CYCLE(12, 2);
        }
        S_WRITE();
        break;

    /* Opcode type 5 (11 bits) */
    case TMS_OP_LI:
        /* Load immediate into a register */
        CYCLE(12, 3);
        src_value = tms9900_read_word(state, state->PC);
        state->PC += 2;
        tms9900_write_register(state, insn & TMS_F_W, src_value);
        SET_ST012(src_value);
        break;

    case TMS_OP_AI:
        /* Add immediate to register */
        CYCLE(14, 4);
        dest_addr = tms9900_get_src_address(state, insn & TMS_F_W, 0);
        dest_value = tms9900_read_word(state, dest_addr);
        src_value = tms9900_read_word(state, state->PC);
        state->PC += 2;
        dest_value = tms9900_add_words(state, dest_value, src_value);
        D_WRITE();
        break;

    case TMS_OP_ANDI:
        /* AND immediate with register */
        CYCLE(14, 4);
        dest_addr = tms9900_get_src_address(state, insn & TMS_F_W, 0);
        dest_value = tms9900_read_word(state, dest_addr);
        dest_value &= tms9900_read_word(state, state->PC);
        state->PC += 2;
        D_WRITE();
        SET_ST012(dest_value);
        break;

    case TMS_OP_ORI:
        /* OR immediate with register */
        CYCLE(14, 4);
        dest_addr = tms9900_get_src_address(state, insn & TMS_F_W, 0);
        dest_value = tms9900_read_word(state, dest_addr);
        dest_value |= tms9900_read_word(state, state->PC);
        state->PC += 2;
        D_WRITE();
        SET_ST012(dest_value);
        break;

    case TMS_OP_CI:
        /* Compare immediate with register */
        CYCLE(14, 3);
        src_addr = tms9900_get_src_address(state, insn & TMS_F_W, 0);
        src_value = tms9900_read_word(state, src_addr);
        dest_value = tms9900_read_word(state, state->PC);
        state->PC += 2;
        tms9900_compare_words(state, src_value, dest_value);
        break;

    case TMS_OP_STWP:
        /* Store workspace pointer */
        CYCLE(8, 2);
        src_addr = tms9900_get_src_address(state, insn & TMS_F_W, 0);
        tms9900_write_word(state, src_addr, state->WP);
        break;

    case TMS_OP_STST:
        /* Store status register */
        CYCLE(8, 2);
        src_addr = tms9900_get_src_address(state, insn & TMS_F_W, 0);
        tms9900_write_word(state, src_addr, state->ST);
        break;

    case TMS_OP_LWPI:
        /* Load workspace pointer immediate */
        CYCLE(10, 2);
        state->WP = tms9900_read_word(state, state->PC);
        state->PC += 2;
        break;

    case TMS_OP_LIMI:
        /* Load immediate of the interrupt mask */
        CYCLE(16, 2);
        src_value = tms9900_read_word(state, state->PC);
        state->PC += 2;
        state->ST &= 0xFFF0;
        state->ST |= src_value & 0x000F;
        break;

    case TMS_OP_IDLE:
        /* Idle the CPU until the next reset, load, or interrupt */
        CYCLE(12, 1);
        state->idle = 1;
        break;

    case TMS_OP_RTWP:
        /* Return to the previous workspace */
        CYCLE(14, 4);
        tms9900_return_to_workspace(state);
        break;

    case TMS_OP_RSET:
    case TMS_OP_CKON:
    case TMS_OP_CKOF:
    case TMS_OP_LREX:
        /* External instructions - ignored */
        CYCLE(12, 1);
        break;

    default:
        /* Unassigned instructions are NOP */
        CYCLE(6, 1);
        break;
    }
}

void tms9900_exec_one(tms9900_state_t *state)
{
    /* Handle any pending interrupts */
    tms9900_handle_interrupts(state);

    /* Nothing further to do if the CPU is idle */
    if (state->idle) {
        CYCLE(1, 0);
        return;
    }

    /* Execute the next instruction */
    tms9900_exec_instruction(state, state->PC, 0);
}
