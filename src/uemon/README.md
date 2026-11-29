
This directory contains a BIOS and machine monitor for the
Usagi Electric TMS9900 Homebrew Mini Computer.

The "uebios.asm" file provides a small BIOS that manages the hardware
facilities like the UART's, timer interrupt, printer, and so on.
API entry points starting at address $0080 allow user programs to
access these facilities.

            RORG >1300
    STROUT  EQU >0084
    ENDTASK EQU >0094
    EXAMPLE LI R2, STRING       ; Load the address of STRING into R2
            BL @STROUT          ; Call the STROUT routine in the BIOS
            B @ENDTASK          ; Jump to the ENDTASK routine in the BIOS
    STRING  TEXT 'Hellorld!'
            BYTE >0D, >0A, 0
            END

The BIOS creates two "tasks" (or processes) for running user code.
Each task is associated with one of the UART's for the two users
that may be present on the system.  The BIOS sets up a separate
workspace and stack for each task and starting running them from the
"START" label.

The tasks are managed with a co-operative multi-tasking kernel.
Each task must regularly "yield" control to the other task to avoid
one task hogging the system.  The BIOS yields automatically when
waiting for UART input, or you can do it yourself with "XOP":

        XOP R11, 0

The "uemon.asm" file includes "uebios.asm" and adds a machine monitor
for interactive system operations.  You can instead use the BIOS with
your own code by including "uebios.asm" and defining the "START" label:

            TITL 'MYMON'
            COPY 'uebios.asm'
    START   ...
            RORG >1000          ; Pad to the 4K ROM size.
            END

When "START" is invoked, R0 will be set to 0 for a warm start or 1
for a cold start.  This allows the user code to determine if RAM
initialization is needed or not.  R1 will be set to the task identifier
of either 0 or 1 to tell the user code which task was started.
R10 will be set up to point to the default stack for the task.
All other registers will be in an unknown state.

## Hellorld!

Type these commands into the machine monitor for the world's greatest program:

    m1300 0202 130c 06a0 0084 0460 0094 4865 6c6c 6f72 6c64 210d 0a00
    g1300
