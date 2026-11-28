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
#include <string.h>

void tms9900_init(tms9900_state_t *state)
{
    memset(state, 0, sizeof(tms9900_state_t));
}

int tms9900_load_rom
    (tms9900_state_t *state, tms9900_address_t address, const char *filename)
{
    FILE *file;
    size_t len;
    uint8_t buffer[BUFSIZ];
    tms9900_address_t posn;
    tms9900_region_t region = {
        .start = address,
        .size = 0,
        .read_only = 1
    };
    if ((file = fopen(filename, "rb")) == NULL) {
        perror(filename);
        return 0;
    }
    while ((len = fread(buffer, 1, sizeof(buffer), file)) != 0) {
        if ((address + len) > (tms9900_address_t)(TMS9900_MEMSZ * 2)) {
            fprintf(stderr, "%s: ROM image is too large\n", filename);
            fclose(file);
            return 0;
        }
        memcpy(((uint8_t *)(state->memory)) + address, buffer, len);
        address += len;
        region.size += len;
    }
    fclose(file);
    for (posn = region.start; posn < (region.start + region.size); posn += 2) {
        /* Convert from big-endian byte order into host byte order */
        tms9900_word_t high, low;
        high = ((uint8_t *)(state->memory))[posn];
        low = ((uint8_t *)(state->memory))[posn + 1];
        state->memory[posn / 2] = (high << 8) | low;
    }
    if (!tms9900_add_region(state, &region)) {
        fprintf(stderr, "%s: Too many memory regions to map the ROM\n", filename);
        return 0;
    }
    return 1;
}

int tms9900_add_ram
    (tms9900_state_t *state, tms9900_address_t start, tms9900_address_t size)
{
    tms9900_region_t region = {
        .start = start,
        .size = size
    };
    return tms9900_add_region(state, &region);
}

int tms9900_add_region(tms9900_state_t *state, const tms9900_region_t *region)
{
    if (state->num_regions < TMS9900_MAX_REGIONS) {
        state->regions[(state->num_regions)++] = *region;
        return 1;
    } else {
        return 0;
    }
}

tms9900_address_t tms9900_resolve_address
    (tms9900_state_t *state, tms9900_word_t word)
{
    /* Memory paging is not yet implemented */
    (void)state;
    return word;
}

const tms9900_region_t *tms9900_find_region
    (tms9900_state_t *state, tms9900_address_t address)
{
    unsigned index;
    for (index = 0; index < state->num_regions; ++index) {
        const tms9900_region_t *region = &(state->regions[index]);
        if (address >= region->start &&
                address < (region->start + region->size)) {
            return region;
        }
    }
    return 0;
}

tms9900_word_t tms9900_read_word
    (tms9900_state_t *state, tms9900_word_t address)
{
    tms9900_address_t addr = tms9900_resolve_address(state, address);
    const tms9900_region_t *region = tms9900_find_region(state, addr);
    if (!region) {
        /* No region mapped at this location */
        return 0;
    }
    if (region->read_word) {
        /* Use the region-specific word memory read operation */
        return (*(region->read_word))(state, region, addr);
    } else if (region->read_byte) {
        /* Use the region-specific byte memory read operation */
        tms9900_word_t word = (*(region->read_byte))(state, region, addr);
        word <<= 8;
        word |= (*(region->read_byte))(state, region, addr + 1);
        return word;
    } else {
        return state->memory[(addr & 0xFFFEU) >> 1];
    }
}

void tms9900_write_word
    (tms9900_state_t *state, tms9900_word_t address, tms9900_word_t value)
{
    tms9900_address_t addr = tms9900_resolve_address(state, address);
    const tms9900_region_t *region = tms9900_find_region(state, addr);
    if (!region || region->read_only) {
        /* No region mapped at this location, or it is read-only */
        return;
    }
    if (region->write_word) {
        /* Use the region-specific word memory write operation */
        (*(region->write_word))(state, region, addr, value);
    } else if (region->write_byte) {
        /* Use the region-specific byte memory write operation */
        (*(region->write_byte))(state, region, addr, value >> 8);
        (*(region->write_byte))(state, region, addr + 1, value & 0x00FF);
    } else {
        state->memory[(addr & 0xFFFEU) >> 1] = value;
    }
}

tms9900_byte_t tms9900_read_byte
    (tms9900_state_t *state, tms9900_word_t address)
{
    tms9900_address_t addr = tms9900_resolve_address(state, address);
    const tms9900_region_t *region = tms9900_find_region(state, addr);
    tms9900_word_t word;
    if (!region) {
        /* No region mapped at this location */
        return 0;
    }
    if (region->read_byte) {
        /* Use the region-specific byte memory read operation */
        return (*(region->read_byte))(state, region, addr);
    } else if (region->read_word) {
        /* Use the region-specific word memory read operation */
        word = (*(region->read_word))(state, region, addr);
    } else {
        word = state->memory[(addr & 0xFFFEU) >> 1];
    }
    if ((addr & 1) != 0) {
        return (tms9900_byte_t)word;
    } else {
        return (tms9900_byte_t)(word >> 8);
    }
}

static tms9900_word_t tms9900_adjust_byte
    (tms9900_word_t word, tms9900_address_t addr, tms9900_byte_t value)
{
    if ((addr & 1) != 0) {
        /* Replace the low byte */
        return (word & 0xFF00U) | value;
    } else {
        /* Replace the high byte */
        return (word & 0x00FFU) | (((tms9900_word_t)value) << 8);
    }
}

void tms9900_write_byte
    (tms9900_state_t *state, tms9900_word_t address, tms9900_byte_t value)
{
    tms9900_address_t addr = tms9900_resolve_address(state, address);
    const tms9900_region_t *region = tms9900_find_region(state, addr);
    tms9900_word_t word;
    if (!region || region->read_only) {
        /* No region mapped at this location, or it is read-only */
        return;
    }
    if (region->write_byte) {
        /* Use the region-specific byte memory write operation */
        (*(region->write_byte))(state, region, addr, value);
    } else if (region->read_word && region->write_word) {
        /* Use the region-specific word memory operations */
        word = (*(region->read_word))(state, region, addr);
        word = tms9900_adjust_byte(word, addr, value);
        (*(region->write_word))(state, region, addr, word);
    } else {
        word = state->memory[(addr & 0xFFFEU) >> 1];
        word = tms9900_adjust_byte(word, addr, value);
        state->memory[(addr & 0xFFFEU) >> 1] = word;
    }
}

tms9900_word_t tms9900_read_register(tms9900_state_t *state, unsigned reg)
{
    if (reg < 16) {
        return tms9900_read_word(state, state->WP + reg * 2);
    } else {
        return 0;
    }
}

void tms9900_write_register
    (tms9900_state_t *state, unsigned reg, tms9900_word_t value)
{
    if (reg < 16) {
        tms9900_write_word(state, state->WP + reg * 2, value);
    }
}

tms9900_byte_t tms9900_read_register_byte(tms9900_state_t *state, unsigned reg)
{
    if (reg < 16) {
        return tms9900_read_byte(state, state->WP + reg * 2);
    } else {
        return 0;
    }
}

void tms9900_write_register_byte
    (tms9900_state_t *state, unsigned reg, tms9900_byte_t value)
{
    if (reg < 16) {
        tms9900_write_byte(state, state->WP + reg * 2, value);
    }
}

void tms9900_switch_to_workspace
    (tms9900_state_t *state, tms9900_word_t address, unsigned interrupt_mask)
{
    tms9900_word_t old_WP = state->WP;
    tms9900_word_t old_PC = state->PC;
    tms9900_word_t old_ST = state->ST;
    state->WP = tms9900_read_word(state, address);
    state->PC = tms9900_read_word(state, address + 2) & 0xFFFE;
    state->ST = (state->ST & 0xFFF0U) | (interrupt_mask & 0x000FU);
    tms9900_write_register(state, 13, old_WP);
    tms9900_write_register(state, 14, old_PC);
    tms9900_write_register(state, 15, old_ST);
    state->skip = 0;
    state->idle = 0;
}

void tms9900_return_to_workspace(tms9900_state_t *state)
{
    state->ST = tms9900_read_register(state, 15);
    state->PC = tms9900_read_register(state, 14) & 0xFFFE;
    state->WP = tms9900_read_register(state, 13);
}

void tms9900_extended_operation
    (tms9900_state_t *state, tms9900_word_t dest, tms9900_word_t src)
{
    tms9900_word_t address = 0x0040 + dest * 4;
    tms9900_word_t old_WP = state->WP;
    tms9900_word_t old_PC = state->PC;
    tms9900_word_t old_ST = state->ST;
    state->WP = tms9900_read_word(state, address);
    state->PC = tms9900_read_word(state, address + 2) & 0xFFFE;
    state->ST = state->ST | TMS_ST6;
    tms9900_write_register(state, 11, src);
    tms9900_write_register(state, 13, old_WP);
    tms9900_write_register(state, 14, old_PC);
    tms9900_write_register(state, 15, old_ST);
    state->skip = 1;
    state->idle = 0;
}

void tms9900_reset(tms9900_state_t *state)
{
    state->cycle_counter += 26 + 5;
    tms9900_switch_to_workspace(state, 0, 0);
}

void tms9900_load(tms9900_state_t *state)
{
    state->cycle_counter += 22 + 5;
    tms9900_switch_to_workspace(state, 0xFFFC, 0);
}

void tms9900_raise_interrupt(tms9900_state_t *state, unsigned level)
{
    if (level > 0 && level < 16) {
        state->pending_interrupts |= 1U << level;
    }
}

void tms9900_lower_interrupt(tms9900_state_t *state, unsigned level)
{
    if (level > 0 && level < 16) {
        state->pending_interrupts &= ~(1U << level);
    }
}

void tms9900_handle_interrupts(tms9900_state_t *state)
{
    unsigned mask = state->ST & 0x000F;
    unsigned level;

    /* If the skip flag is set, then we have just executed a BLWP or XOP
     * instruction and we need to wait one instruction time to let the
     * destination code invoke a LIMI instruction if it needs to. */
    if (state->skip) {
        state->skip = 0;
        return;
    }

    /* Is there a pending interrupt that is allowed by the interrupt mask? */
    for (level = 1; level < 16 && level <= mask; ++level) {
        if ((state->pending_interrupts & (1U << level)) != 0) {
            /* We have found a pending interrupt to be serviced */
            state->cycle_counter += 22 + 5;
            tms9900_switch_to_workspace(state, level * 4, level - 1);
            break;
        }
    }
}
