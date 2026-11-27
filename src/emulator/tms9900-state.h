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

#ifndef TMS9900_STATE_H
#define TMS9900_STATE_H

#include "tms9900-opcodes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Size of main memory in 16-bit words.
 */
#define TMS9900_MEMSZ 32768

/**
 * @brief Maximum number of memory regions that may be defined.
 */
#define TMS9900_MAX_REGIONS 32

/**
 * @brief Type for a byte in memory on a TMS9900 machine.
 */
typedef uint8_t tms9900_byte_t;

/**
 * @brief Type for a word in memory on a TMS9900 machine.
 */
typedef uint16_t tms9900_word_t;

/**
 * @brief Type for an address into memory.
 *
 * Addresses may be larger than 16 bits for paged memory systems.
 */
typedef uint32_t tms9900_address_t;

/**
 * @brief Type definition for a memory region.
 */
typedef struct tms9900_region_s tms9900_region_t;

/**
 * @brief State of the TMS9900 machine.
 */
typedef struct tms9900_state_s tms9900_state_t;

/**
 * @brief Information that describes a memory region.
 */
struct tms9900_region_s
{
    /** Start of the memory region */
    tms9900_address_t start;

    /** Size of the memory region in bytes */
    tms9900_address_t size;

    /** Non-zero if the region is read-only (usually for ROM) */
    unsigned char read_only;

    /**
     * @brief Reads from a word within this memory region.
     *
     * @param[in,out] state The state of the machine.
     * @param[in] region Points to the region to read from.
     * @param[in] address Address to read from, which will always be even.
     * Subtract "start" to get the offset into the region.
     *
     * @return The word that was read.
     *
     * If this pointer is NULL, then use the default RAM read behaviour.
     */
    tms9900_word_t (*read_word)
        (tms9900_state_t *state, const tms9900_region_t *region,
         tms9900_address_t address);

    /**
     * @brief Writes to a word within this memory region.
     *
     * @param[in,out] state The state of the machine.
     * @param[in] region Points to the region to write to.
     * @param[in] address Address to write to, which will always be even.
     * Subtract "start" to get the offset into the region.
     * @param[in] value Word value to write.
     *
     * If this pointer is NULL, then use the default RAM write behaviour.
     */
    void (*write_word)
        (tms9900_state_t *state, const tms9900_region_t *region,
         tms9900_address_t address, tms9900_word_t value);

    /**
     * @brief Reads from a byte within this memory region.
     *
     * @param[in,out] state The state of the machine.
     * @param[in] region Points to the region to read from.
     * @param[in] address Address to read from.  Subtract "start" to
     * get the offset into the region.
     *
     * @return The byte that was read.
     *
     * If this pointer is NULL, then use "read_word" if present and
     * extract the high or low byte.  Otherwise use the default RAM
     * read behaviour.
     */
    tms9900_byte_t (*read_byte)
        (tms9900_state_t *state, const tms9900_region_t *region,
         tms9900_address_t address);

    /**
     * @brief Writes to a byte within this memory region.
     *
     * @param[in,out] state The state of the machine.
     * @param[in] region Points to the region to write to.
     * @param[in] address Address to write to.  Subtract "start" to
     * get the offset into the region.
     * @param[in] value Byte value to write.
     *
     * If this pointer is NULL, then use "read_word" and "write_word"
     * if present to replace the high or low byte.  Otherwise use the
     * default RAM read and write behaviour to replace the byte.
     */
    void (*write_byte)
        (tms9900_state_t *state, const tms9900_region_t *region,
         tms9900_address_t address, tms9900_word_t value);
};

/**
 * @brief State of the TMS9900 machine.
 */
struct tms9900_state_s
{
    /** Workspace pointer */
    tms9900_word_t WP;

    /** Program counter */
    tms9900_word_t PC;

    /** Status register */
    tms9900_word_t ST;

    /** Default main memory block if a region doesn't have its own memory. */
    tms9900_word_t memory[TMS9900_MEMSZ];

    /** Allocated memory regions */
    tms9900_region_t regions[TMS9900_MAX_REGIONS];

    /** Number of regions that are currently active */
    unsigned num_regions;

    /** Number of wait states for memory accesses */
    unsigned wait_states;

    /** Mask for all pending interrupt levels between 1 and 15 */
    uint16_t pending_interrupts;

    /** Skip pending interrupt checks during the next instruction */
    uint8_t skip;

    /** Non-zero if the CPU is idle waiting for reset, load, or interrupt */
    uint8_t idle;

    /** Debug mode which forces instruction dissembly during execution */
    uint8_t debug_mode;

    /** Number of machine cycles that have elapsed since startup */
    uint64_t cycle_counter;
};

/**
 * @brief Initializes the state of the TMS9900 machine.
 *
 * @param[out] state The state of the machine.
 */
void tms9900_init(tms9900_state_t *state);

/**
 * @brief Loads a ROM image into the TMS9900 machine state.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] address The address to load the ROM image at.
 * @param[in] filename The name of the ROM file to load.
 *
 * @return Non-zero on success, or zero on error.  The error will have
 * already been reported to stderr.
 *
 * The ROM image is assumed to contain big-endian 16-bit words.
 *
 * This function will create a read-only region for the ROM.
 */
int tms9900_load_rom
    (tms9900_state_t *state, tms9900_address_t address, const char *filename);

/**
 * @brief Adds a simple RAM region to the memory space.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] start Starting address of the region.
 * @param[in] size Size of the region in bytes.
 *
 * @return Non-zero if the region was added, or zero if too many regions.
 */
int tms9900_add_ram
    (tms9900_state_t *state, tms9900_address_t start, tms9900_address_t size);

/**
 * @brief Adds a user-defined region to the memory space, usually for I/O.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] region The region details to add.
 *
 * @return Non-zero if the region was added, or zero if too many regions.
 */
int tms9900_add_region(tms9900_state_t *state, const tms9900_region_t *region);

/**
 * @brief Resolves a 16-bit word into a full memory address, taking
 * memory paging into account (if relevant).
 *
 * @param[in,out] state The state of the machine.
 * @param[in] word The word to convert into an address.
 *
 * @return The resolved address, which may simply be @a word if
 * memory paging is not in use.
 */
tms9900_address_t tms9900_resolve_address
    (tms9900_state_t *state, tms9900_word_t word);

/**
 * @brief Finds the memory region associated with an address.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] address The address to look for.
 *
 * @return A pointer to the memory region, or NULL if none found.
 */
const tms9900_region_t *tms9900_find_region
    (tms9900_state_t *state, tms9900_address_t address);

/**
 * @brief Reads from a word in memory.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] address Unresolved address to read from.  If this value is odd,
 * then the low bit will be AND'ed off to create an even address.
 *
 * @return The word that was read.
 */
tms9900_word_t tms9900_read_word
    (tms9900_state_t *state, tms9900_word_t address);

/**
 * @brief Writes to a word in memory.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] address Unresolved address to write to.  If this value is odd,
 * then the low bit will be AND'ed off to create an even address.
 * @param[in] value Word value to write.
 */
void tms9900_write_word
    (tms9900_state_t *state, tms9900_word_t address, tms9900_word_t value);

/**
 * @brief Reads from a byte in memory.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] address Unresolved address to read from.
 *
 * @return The byte that was read.
 */
tms9900_byte_t tms9900_read_byte
    (tms9900_state_t *state, tms9900_word_t address);

/**
 * @brief Writes to a byte in memory.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] address Unresolved address to write to.
 * @param[in] value Byte value to write.
 */
void tms9900_write_byte
    (tms9900_state_t *state, tms9900_word_t address, tms9900_byte_t value);

/**
 * @brief Reads the value of a workspace register.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] reg Register number between 0 and 15.
 *
 * @return The value of the register.
 */
tms9900_word_t tms9900_read_register(tms9900_state_t *state, unsigned reg);

/**
 * @brief Writes a value to a workspace register.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] reg Register number between 0 and 15.
 * @param[in] value Value to write to the register.
 */
void tms9900_write_register
    (tms9900_state_t *state, unsigned reg, tms9900_word_t value);

/**
 * @brief Reads the value of a workspace register as a byte.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] reg Register number between 0 and 15.
 *
 * @return The value of the high byte of the register.
 */
tms9900_byte_t tms9900_read_register_byte(tms9900_state_t *state, unsigned reg);

/**
 * @brief Writes a byte value to the high byte of a workspace register.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] reg Register number between 0 and 15.
 * @param[in] value Value to write to the register.
 */
void tms9900_write_register_byte
    (tms9900_state_t *state, unsigned reg, tms9900_byte_t value);

/**
 * @brief Switches to a new workspace.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] address of the worksapce to switch to.
 * @param[in] interrupt_mask New interrupt mask to set in ST.
 */
void tms9900_switch_to_workspace
    (tms9900_state_t *state, tms9900_word_t address, unsigned interrupt_mask);

/**
 * @brief Returns to the workspace that switched to us.
 *
 * @param[in,out] state The state of the machine.
 */
void tms9900_return_to_workspace(tms9900_state_t *state);

/**
 * @brief Performs an extended operation.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] dest Destination of the XOP, 0 to 15.
 * @param[in] src Source address to pass in the new workspace's R11.
 */
void tms9900_extended_operation
    (tms9900_state_t *state, tms9900_word_t dest, tms9900_word_t src);

/**
 * @brief Resets the CPU using the vector at address 0000.
 *
 * @param[in,out] state The state of the machine.
 */
void tms9900_reset(tms9900_state_t *state);

/**
 * @brief Performs a "LOAD" on the CPU using the vector at address FFFC.
 *
 * @param[in,out] state The state of the machine.
 */
void tms9900_load(tms9900_state_t *state);

/**
 * @brief Raises an interrupt request with the CPU.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] level Interrupt level between 1 and 15.
 *
 * The interrupt will persist until tms9900_lower_interrupt() is called.
 * If the interrupt mask allows the level, and there are no higher priority
 * interrupts in progress, then this will cause the interrupt handler to
 * be invoked.
 */
void tms9900_raise_interrupt(tms9900_state_t *state, unsigned level);

/**
 * @brief Lowers an interrupt request from the CPU.
 *
 * @param[in,out] state The state of the machine.
 * @param[in] level Interrupt level between 1 and 15.
 *
 * This should be called when the program tells the I/O device that the
 * interrupt has been serviced.
 */
void tms9900_lower_interrupt(tms9900_state_t *state, unsigned level);

/**
 * @brief Handles any pending interrupts.
 *
 * @param[in,out] state The state of the machine.
 */
void tms9900_handle_interrupts(tms9900_state_t *state);

/**
 * @brief Executes a single instruction.
 *
 * @param[in,out] state The state of the machine.
 */
void tms9900_exec_one(tms9900_state_t *state);

#ifdef __cplusplus
}
#endif

#endif
