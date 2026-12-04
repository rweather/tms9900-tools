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

#define _GNU_SOURCE
#include "tms9900-state.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <getopt.h>
#include <time.h>
#include <poll.h>
#include <termios.h>
#include <unistd.h>

/* MUX 0 MMIO ADDRESSES */
#define M0STAT  0xF000      /* THRE onto Bus[8], DR onto Bus[9] */
#define M0RERD  0xF002      /* Clear DR, connect Reveiver Reg. to Bus[15:8] */
#define M0THLO  0xF004      /* Load Bus[15:8] into Transmit Holding Reg. */
#define M0RSET  0xF006      /* Reset interrupt flip flop */
/* MUX 1 MMIO ADDRESSES */
#define M1STAT  0xF008      /* THRE onto Bus[8], DR onto Bus[9] */
#define M1RERD  0xF00A      /* Clear DR, connect Reveiver Reg. to Bus[15:8] */
#define M1THLO  0xF00C      /* Load Bus[15:8] into Transmit Holding Reg. */
#define M1RSET  0xF00E      /* Reset interrupt flip flop */
/* TIMER MMIO ADDRESS */
#define TIRSET  0xF010      /* Reset Timer Interrupt Flip Flop */
/* PARALLEL PORT MMIO ADDRESSES */
#define PRBUSY  0xF012      /* Puts the printer busy signal onto Bus[8] */
#define PPRFED  0xF014      /* Feed paper through the printer */
#define PRSTRB  0xF016      /* Load Data Bus[15:8] into buffer to print */

/* Interrupt levels */
#define MX0INTL 3           /* MUX 0 UART */
#define MX1INTL 4           /* MUX 1 UART */
#define TIMINTL 5           /* Timer interrupt */

#define MAX_BUF 256

typedef struct
{
    int active;
    uint8_t rxbuf[MAX_BUF];
    size_t rxlen;

} terminal_t;

static tms9900_state_t tms;

static terminal_t uart0 = {
    .active = 1
};
static terminal_t uart1 = {
    .active = 0
};

static tms9900_word_t io_read_word
    (tms9900_state_t *state, const tms9900_region_t *region,
     tms9900_address_t address);
static void io_write_word
    (tms9900_state_t *state, const tms9900_region_t *region,
     tms9900_address_t address, tms9900_word_t value);
static void switch_terminals(void);
static void dump_opcode_table(void);

static tms9900_region_t const io_region = {
    .start = 0xF000,
    .size  = 0x0FFC,
    .read_word = io_read_word,
    .write_word = io_write_word
};

static void usage(const char *progname)
{
    fprintf(stderr, "Usage: %s [-qv] boot-rom.bin [cartridge-rom.bin]\n", progname);
}

/* Update the deadline for the system timer tick */
static void update_timer(struct timespec *timer)
{
    timer->tv_nsec += 15873015; /* 63Hz */
    if (timer->tv_nsec >= 1000000000) {
        ++(timer->tv_sec);
        timer->tv_nsec -= 1000000000;
    }
}

int main(int argc, char *argv[])
{
    int opt;
    int quiet = 0;
    int verbose = 0;
    int running;
    uint64_t elapsed_ns;
    uint64_t checkpoint_counter;
    struct timespec checkpoint_time;
    struct timespec sleep_to_time;
    struct timespec next_timer_interrupt;
    struct timespec now_time;
    struct timespec next_timeout;
    struct pollfd fds[1] = {
        { .fd = 0, .events = POLLIN, .revents = 0 }
    };
    struct termios old_termios;
    struct termios new_termios;

    /* Parse the command-line options */
    while ((opt = getopt(argc, argv, "qvt")) >= 0) {
        if (opt == 'q') {
            quiet = 1;
        } else if (opt == 'v') {
            verbose = 1;
        } else if (opt == 't') {
            dump_opcode_table();
            return 0;
        } else {
            usage(argv[0]);
            return 1;
        }
    }
    if (optind >= argc) {
        usage(argv[0]);
        return 1;
    }

    /*
     * Initialize the machine and set up the memory regions as though we are
     * running on the Usagi Electric Homebrew TMS9900 Mini Computer.
     *
     * 0x0000 to 0x0FFF     2K words of boot ROM
     * 0x1000 to 0x3FFF     6K words of main SRAM
     * 0x4000 to 0x6FFF     6K words of expansion SRAM
     * 0x7000 to 0xCFFF     Unassigned
     * 0xD000 to 0xEFFF     4K words of cartridge ROM
     * 0xF000 to 0xFFFB     MMIO space
     * 0xFFFC to 0xFFFF     LOAD signal vector
     */
    tms9900_init(&tms);
    if (verbose) {
        tms.debug_mode = 1;
    }
    if (!tms9900_load_rom(&tms, 0, argv[optind])) {
        return 1;
    }
    tms9900_add_ram(&tms, 0x1000, 12 * 1024 * 2);
    if ((optind + 1) < argc) {
        /* Also load the cartridge ROM */
        if (!tms9900_load_rom(&tms, 0xD000, argv[optind + 1])) {
            return 1;
        }
    }
    tms9900_add_region(&tms, &io_region);

    /* Switch the tty to raw mode */
    if (tcgetattr(0, &old_termios) < 0) {
        perror("tcgetattr");
        return 1;
    }
    new_termios = old_termios;
    cfmakeraw(&new_termios);
    if (tcsetattr(0, TCSANOW, &new_termios) < 0) {
        perror("tcsetattr");
        return 1;
    }

    /* Reset the machine and start running instructions */
    if (!quiet) {
        printf("TMS9900 emulator running, CTRL-Q to quit, CTRL-T to switch terminals.\r\n\r\n");
    }
    tms9900_reset(&tms);
    running = 1;
    checkpoint_counter = tms.cycle_counter;
    clock_gettime(CLOCK_MONOTONIC, &checkpoint_time);
    next_timer_interrupt = checkpoint_time;
    update_timer(&next_timer_interrupt);
    while (running) {
        /* Execute a single instruction */
        tms9900_exec_one(&tms);

        /* Suppress IDLE mode, as it isn't useful in this emulator */
        tms.idle = 0;

        /* Simulate the actual speed of the computer (3MHz) */
        elapsed_ns = (tms.cycle_counter - checkpoint_counter) * 333.333;
        sleep_to_time = checkpoint_time;
        sleep_to_time.tv_nsec += elapsed_ns % 1000000000;
        sleep_to_time.tv_sec += elapsed_ns / 1000000000;
        while (sleep_to_time.tv_nsec >= 1000000000) {
            sleep_to_time.tv_nsec -= 1000000000;
            ++(sleep_to_time.tv_sec);
        }
        clock_gettime(CLOCK_MONOTONIC, &now_time);
        if (next_timer_interrupt.tv_sec < now_time.tv_sec ||
                (next_timer_interrupt.tv_sec == now_time.tv_sec &&
                 next_timer_interrupt.tv_nsec <= now_time.tv_nsec)) {
            /* Raise the timer interrupt flag */
            tms9900_raise_interrupt(&tms, TIMINTL);

            /* Change the sleep-to time to now to service the interrupt */
            next_timeout = now_time;

            /* Update the time when the timer interrupt will next fire off */
            update_timer(&next_timer_interrupt);
        } else {
            /* Is the next timer interrupt sooner than the sleep-to time? */
            if (next_timer_interrupt.tv_sec < sleep_to_time.tv_sec ||
                    (next_timer_interrupt.tv_sec == sleep_to_time.tv_sec &&
                     next_timer_interrupt.tv_nsec < sleep_to_time.tv_nsec)) {
                next_timeout = next_timer_interrupt;
            } else {
                next_timeout = sleep_to_time;
            }
        }
        if (now_time.tv_sec > next_timeout.tv_sec ||
                (now_time.tv_sec == next_timeout.tv_sec &&
                 now_time.tv_nsec >= next_timeout.tv_nsec)) {
            /* Deadline has already passed, so resynchronise on "now" */
            checkpoint_counter = tms.cycle_counter;
            checkpoint_time = now_time;
        } else {
            /* Poll for input while waiting to catch up */
            struct timespec delta_time;
            if (next_timeout.tv_sec < now_time.tv_sec) {
                delta_time.tv_sec = 0;
                delta_time.tv_nsec = 0;
            } else if (next_timeout.tv_sec == now_time.tv_sec) {
                delta_time.tv_sec = 0;
                delta_time.tv_nsec =
                    next_timeout.tv_nsec - now_time.tv_nsec;
            } else {
                delta_time.tv_sec =
                    next_timeout.tv_sec - now_time.tv_sec - 1;
                delta_time.tv_nsec =
                    1000000000 - now_time.tv_sec + next_timeout.tv_nsec;
            }
            fds[0].revents = 0;
            if (ppoll(fds, 1, &delta_time, NULL) > 0) {
                int ch = fgetc(stdin);
                if (ch == 0x11) {
                    /* CTRL-Q quits the emulator */
                    running = 0;
                } else if (ch == 0x14) {
                    /* CTRL-T switches to the other UART */
                    switch_terminals();
                } else if (ch >= 0) {
                    /* Stuff the character into the active UART's buffer */
                    if (uart0.active && uart0.rxlen < MAX_BUF) {
                        uart0.rxbuf[(uart0.rxlen)++] = (uint8_t)ch;
                        tms9900_raise_interrupt(&tms, MX0INTL);
                    } else if (uart1.active && uart1.rxlen < MAX_BUF) {
                        uart1.rxbuf[(uart1.rxlen)++] = (uint8_t)ch;
                        tms9900_raise_interrupt(&tms, MX1INTL);
                    }
                }
            }
        }
    }

    /* Restore the tty settings */
    tcsetattr(0, TCSANOW, &old_termios);

    /* Done */
    return 0;
}

static tms9900_word_t io_read_word
    (tms9900_state_t *state, const tms9900_region_t *region,
     tms9900_address_t address)
{
    (void)state;
    (void)region;
    switch (address) {
    case M0STAT:
        /* Status of the MUX 0 UART */
        if (uart0.rxlen) {
            return ~0x0300; /* RX and TX both ready */
        } else {
            return ~0x0100; /* TX ready only */
        }
        break;

    case M0RERD:
        /* Get the incoming MUX 0 UART byte */
        if (uart0.rxlen) {
            tms9900_word_t ch = ((tms9900_word_t)(uart0.rxbuf[0])) << 8;
            --(uart0.rxlen);
            memmove(uart0.rxbuf, uart0.rxbuf + 1, uart0.rxlen);
            return ch;
        }
        break;

    case M1STAT:
        /* Status of the MUX 1 UART */
        if (uart1.rxlen) {
            return ~0x0300; /* RX and TX both ready */
        } else {
            return ~0x0100; /* TX ready only */
        }
        break;

    case M1RERD:
        /* Get the incoming MUX 1 UART byte */
        if (uart1.rxlen) {
            tms9900_word_t ch = ((tms9900_word_t)(uart1.rxbuf[0])) << 8;
            --(uart1.rxlen);
            memmove(uart1.rxbuf, uart1.rxbuf + 1, uart1.rxlen);
            return ch;
        }
        break;
    }
    return 0;
}

static void io_write_word
    (tms9900_state_t *state, const tms9900_region_t *region,
     tms9900_address_t address, tms9900_word_t value)
{
    (void)region;
    switch (address) {
    case M0THLO:
        /* Transmit on the MUX 0 UART if it is the active terminal */
        if (uart0.active) {
            putc((value >> 8) & 0xFF, stdout);
            fflush(stdout);
        }

        /* Raise UART interrupt to simulate THRE after byte is transmitted */
        tms9900_raise_interrupt(state, MX0INTL);
        break;

    case M0RSET:
        /* Clear the TX and RX interrupt signals for the MUX 0 UART */
        if (uart0.rxlen) {
            /* There are still bytes available, so keep the interrupt up */
            tms9900_raise_interrupt(state, MX0INTL);
        } else {
            tms9900_lower_interrupt(state, MX0INTL);
        }
        break;

    case M1THLO:
        /* Transmit on the MUX 1 UART if it is the active terminal */
        if (uart1.active) {
            putc((value >> 8) & 0xFF, stdout);
            fflush(stdout);
        }

        /* Raise UART interrupt to simulate THRE after byte is transmitted */
        tms9900_raise_interrupt(state, MX1INTL);
        break;

    case M1RSET:
        /* Clear the TX and RX interrupt signals for the MUX 1 UART */
        if (uart1.rxlen) {
            /* There are still bytes available, so keep the interrupt up */
            tms9900_raise_interrupt(state, MX1INTL);
        } else {
            tms9900_lower_interrupt(state, MX1INTL);
        }
        break;

    case TIRSET:
        /* Reset the timer interrupt */
        tms9900_lower_interrupt(state, TIMINTL);
        break;
    }
}

static void switch_terminals(void)
{
    if (uart0.active) {
        printf("Switched to MUX 1 UART\r\n");
        fflush(stdout);
        uart0.active = 0;
        uart1.active = 1;
    } else {
        printf("Switched to MUX 0 UART\r\n");
        fflush(stdout);
        uart0.active = 1;
        uart1.active = 0;
    }
}

#define MAX_OPCODES 128 /* Actually 69, but leave some room just in case */

static int opcode_compare(const void *e1, const void *e2)
{
    const tms9900_opcode_info_t *info1 = e1;
    const tms9900_opcode_info_t *info2 = e2;
    return ((int)(info2->opcode)) - info1->opcode;
}

/* Dump the opcode table in a form that can be used
 * in the monitor's built-in disassembler */
static void dump_opcode_table(void)
{
    tms9900_opcode_info_t sorted[MAX_OPCODES];
    const tms9900_opcode_info_t *info;
    char buf[16];
    int count, index;
    for (count = 0, info = tms9900_opcodes;
            count < MAX_OPCODES && info->name; ++info) {
        sorted[count++] = *info;
    }
    qsort(sorted, count, sizeof(sorted[0]), opcode_compare);
    printf("OPTAB\n");
    for (index = 0; index < count; ++index) {
        info = &(sorted[index]);
        snprintf(buf, sizeof(buf), "%s    ", info->name);
        printf("    DATA >%04X ; %s\n    DATA >%04X\n    DATA >%02X%02X\n    DATA >%02X%02X\n",
               info->opcode | info->operand_types,
               info->name,
               (~tms9900_get_opcode_mask(info->opcode)) & 0xFFFF,
               buf[0], buf[1], buf[2], buf[3]);
    }
    printf("OPEND\n");
    printf("    DATA >000F ; DATA\n    DATA >0000\n    DATA >4441\n    DATA >5441\n");
}
