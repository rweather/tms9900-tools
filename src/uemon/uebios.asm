********************************************************************************
*          BIOS for the Usagi Electric TMS9900 Homebrew Mini Computer
********************************************************************************
*
********************************************************************************
*         Allocate space in RAM for interrupts and control structures
*                     Total: 768 bytes of reserved RAM
********************************************************************************
*
        RORG >1000      ; RAM start
RSTWP   BSS 32          ; Set aside 32 bytes/16 words for primary workspace
MX0WP   BSS 32          ; Next 32 bytes for MUX 0 interrupt workspace
MX1WP   BSS 32          ; Next 32 bytes for MUX 1 interrupt workspace
TIMWP   BSS 32          ; Next 32 bytes for TIMER based interrupt workspace
UNUSWP  BSS 32          ; Next 32 bytes for unused interrupts
SPARWP  BSS 96          ; Spare space for other interrupts or program storage
TASK0   BSS 256         ; Workspace, control words, and stack for task 0.
TASK1   BSS 256         ; Workspace, control words, and stack for task 1.
TASKSZ  EQU 128         ; Size of a task structure, excluding the line buffer.
*
* Start of user RAM.
*
URAM    EQU >1300
*
********************************************************************************
*                   Define the memory mapped I/O addresses
********************************************************************************
*
* MUX 0 MMIO ADDRESSES
M0STAT  EQU >F000       ; THRE onto Bus[8], DR onto Bus[9]
M0RERD  EQU >F002       ; Clear DR, connect Reveiver Reg. to Bus[15:8]
M0THLO  EQU >F004       ; Load Bus[15:8] into Transmit Holding Reg.
M0RSET  EQU >F006       ; Reset interrupt flip flop
* MUX 1 MMIO ADDRESSES
M1STAT  EQU >F008       ; THRE onto Bus[8], DR onto Bus[9]
M1RERD  EQU >F00A       ; Clear DR, connect Reveiver Reg. to Bus[15:8]
M1THLO  EQU >F00C       ; Load Bus[15:8] into Transmit Holding Reg.
M1RSET  EQU >F00E       ; Reset interrupt flip flop
* TIMER MMIO ADDRESS
TIRSET  EQU >F010       ; Reset Timer Interrupt Flip Flop
* PARALLEL PORT MMIO ADDRESSES
PRBUSY  EQU >F012       ; Puts the printer busy signal onto Bus[8]
PPRFED  EQU >F014       ; Feed paper through the printer
PRSTRB  EQU >F016       ; Load Data Bus[15:8] into buffer to print
*
********************************************************************************
*             Serial receive buffers for the two UART's
********************************************************************************
*
MX0BUF  EQU MX0WP+8     ; Serial receive buffer for the MUX 0 UART (16 bytes)
MX1BUF  EQU MX1WP+8     ; Serial receive buffer for the MUX 1 UART (16 bytes)
*
********************************************************************************
*    Control words in TASK0 and TASK1 just beyond the workspace registers
********************************************************************************
*
TUARTO  EQU 32          ; Address of UART output routine (MX0SND or MX1SND).
TUARTI  EQU 34          ; Address of UART input routine (MX0RCV or MX1RCV).
TUARTP  EQU 36          ; Address of UART poll routine (MX0POL or MX1POL).
TRANDH  EQU 38          ; Random number seed high.
TRANDL  EQU 40          ; Random number seed low.
TUSER1  EQU 42          ; Task-specific user storage for high-level programs.
TUSER2  EQU 44          ; Task-specific user storage for high-level programs.
*
********************************************************************************
*           Define the workspaces and PC's for the interrupt levels
********************************************************************************
*
        RORG >0000
        DATA RSTWP      ; Reset Level / Primary interrupt
        DATA RSTPC
        DATA UNUSWP     ; Interrupt level 1 interrupt (unused)
        DATA UNUSPC
        DATA UNUSWP     ; Tape drive interrupt (unused)
        DATA UNUSPC
        DATA MX0WP      ; MUX 0 UART interrupt
        DATA MX0PC
        DATA MX1WP      ; MUX 1 UART interrupt
        DATA MX1PC
        DATA TIMWP      ; Timer interrupt
        DATA TIMPC
        DATA UNUSWP     ; Interrupt level 6 interrupt (unused)
        DATA UNUSPC
        DATA UNUSWP     ; Interrupt level 7 interrupt (unused)
        DATA UNUSPC
        DATA UNUSWP     ; Interrupt level 8 interrupt (unused)
        DATA UNUSPC
        DATA UNUSWP     ; Interrupt level 9 interrupt (unused)
        DATA UNUSPC
        DATA UNUSWP     ; Interrupt level 10 interrupt (unused)
        DATA UNUSPC
        DATA UNUSWP     ; Interrupt level 11 interrupt (unused)
        DATA UNUSPC
        DATA UNUSWP     ; Interrupt level 12 interrupt (unused)
        DATA UNUSPC
        DATA UNUSWP     ; Interrupt level 13 interrupt (unused)
        DATA UNUSPC
        DATA UNUSWP     ; Interrupt level 14 interrupt (unused)
        DATA UNUSPC
        DATA UNUSWP     ; Interrupt level 15 interrupt (unused)
        DATA UNUSPC
*
********************************************************************************
*                        Define the XOP vectors
*
* XOP0 yields control to the other task.  Use as follows with any source:
*
*       XOP src, 0
*
* XOP1 is intended to be used as a breakpoint instruction in memory monitors.
*
********************************************************************************
*
        RORG >0040
        DATA RSTWP      ; XOP0 - Yield to the other task.
        DATA YIELD
        DATA RSTWP      ; XOP1 - Breakpoint.
        DATA BRKPT
*
********************************************************************************
*       Defined entry points to access BIOS features from user programs
*
* These entry points are accessed from user code with the "BL" instruction.
* For example, "BL @0080" will output the character in the high byte of R1
* to the terminal associated with the current task (MUX 0 UART or MUX 1 UART).
*
* BIOS routines assign the workspace registers as follows:
*
*       R0-R3   General purpose, may be destroyed by the subroutine
*       R4-R9   General purpose, must be preserved by the subroutine
*       R10     Stack pointer, grows downwards in memory
*       R11     Link register for subroutine calls.  Must be saved on the
*               stack if the subroutine calls other subroutines.
*       R12     Reserved for CRU addressing
*       R13     Saved WP for context switching
*       R14     Saved PC for context switching
*       R15     Saved ST for context switching
*
* CHROUT (0080)
*       Outputs the character in the high byte of R1 to the UART
*       associated with the current task.
* STROUT (0084)
*       Outputs the NUL-terminated string that is pointed to by R2 to the
*       UART associated with the current task.
* CHRIN (0088)
*       Waits for an ASCII character from the UART associated with the
*       current task.  R2 is the timeout in system ticks.  The character is
*       returned in the high byte of R1 with the low byte set to zero.
*       FFFF is returned in R1 if a timeout occurs.  A value of zero in R2
*       indicates to check for a character and return immediately.
*       A value in R2 of FFFF indicates to wait indefinitely with no timeout.
* CHRPOLL (008C)
*       Sees if there is a character in the input buffer and returns it
*       without removing it from the buffer.  The character is returned
*       in the high byte of R1 with the low byte set to zero.
*       If there is no character available, R1 is set to FFFF.
* PRCHR (0090)
*       Prints the character in the high byte of R1 to the printer.
*       Returns 0 in R1 if the character was sent or FFFF if the
*       printer is out of paper.
* ENDTASK (0094)
*       Ends the current task, unwinds the stack, and returns to START.
* SYSTICK (0098)
*       Returns the value of the 16-bit system tick timer in R1.
*       The system tick timer counts the number of timer interrupts
*       that have occurred since system reset.  Wraps around every
*       17 minutes or so, so timeouts should be less than that.
* DELAY (009C)
*       Delay for R1 system ticks.
* GETLN (00A0)
*       Gets a line of input into the task specific line buffer from the UART
*       associated with the current task.  The line will be NUL-terminated.
*       On entry, R1 is the prompt character to display, or zero for no prompt.
*       On exit, R1 will point to the task-specific line buffer or R1 will be
*       set to zero if the BREAK key was pressed.  Maximum of 127 characters
*       in a line, plus a NUL.
* GETLNU (00A4)
*       Same as GETLN but convert the line to upper case afterwards.
*       Characters within double quotes are not converted to upper case.
* TASKID (00A8)
*       Returns the number of the current task (0 or 1) in R1.  This can
*       be helpful when a task needs to allocate task-specific memory
*       for multiple instances of the same code.
* RANDOM (00AC)
*       Generates a 32-bit random number for the current task.  The random
*       number seed is incremented by UART input in the current task to
*       provide some amount of randomness while waiting for input.  The
*       random value is returned in R1 (high word) and R2 (low word).
*       The high bits are more random than the low bits.
* CRLF (00B0)
*       Prints CRLF to the UART for the current task.
* CTRLC (00B4)
*       Prints "^C" and a CRLF to the UART for the current task.
* PRBS (00B8)
*       Prints backspace, space, backspace to erase the last character.
* PRHEX (00BC)
*       Prints the contents of R1 in hexadecimal to the UART for the
*       current task.
* PRDEC (00C0)
*       Prints the contents of R1 in decimal to the UART for the
*       current task.  If R2 is zero, then R1 is unsigned, otherwise signed.
*
********************************************************************************
*
            RORG >0080
* Pre-defined BIOS entry points.
CHROUT      B @XCHROUT          ; 0080
STROUT      B @XSTROUT          ; 0084
CHRIN       B @XCHRIN           ; 0088
CHRPOLL     B @XCHRPOLL         ; 008C
PRCHR       B @XPRCHR           ; 0090
ENDTASK     B @XENDTASK         ; 0094
SYSTICK     B @XSYSTICK         ; 0098
DELAY       B @XDELAY           ; 009C
GETLN       B @XGETLN           ; 00A0
GETLNU      B @XGETLNU          ; 00A4
TASKID      B @XTASKID          ; 00A8
RANDOM      B @XRANDOM          ; 00AC
CRLF        B @XCRLF            ; 00B0
CTRLC       B @XCTRLC           ; 00B4
PRBS        B @XPRBS            ; 00B8
PRHEX       B @XPRHEX           ; 00BC
PRDEC       B @XPRDEC           ; 00C0
* Reserved BIOS entry points for future use.  Currently they do nothing.
            B @RESERV           ; 00C4
            B @RESERV           ; 00C8
            B @RESERV           ; 00CC
*
RESERV      B *R11              ; Do nothing, just return.
*
********************************************************************************
*                            Reset entry point
********************************************************************************
*
IMASK   EQU 7               ; Normal interrupt mask.
RSTPC   LIMI 0              ; Disable all interrrupts until we are set up.
*
        LI R0, 2000         ; Reset delay to let the power rails on the
RSTDLY  DEC R0              ; daughter chips settle before we start
        JNE RSTDLY          ; banging values into daughter chip registers.
*
* Clear the UART receive interrupts by reading any pending bytes.
*
        MOV @M0RERD, R0
        MOV @M1RERD, R0
*
* Clear the workspaces for all tasks and interrupts to zero at startup.
*
        CLR R0
        LI R1, TASK1+TASKSZ-MX0WP-2
RSTCLR  MOV R0, @MX0WP(R1)
        DECT R1
        JNC RSTCLR
*
* Set up the manager task, user task 0, and user task 1.
*
* The manager task runs within the current RSTWP workspace and uses the
* following register assignments:
*
*   R1  WP for task 0
*   R2  PC for task 0
*   R3  ST for task 0
*   R4  WP for task 1
*   R5  PC for task 1
*   R6  ST for task 1
*
        LI R0, TASK0+TASKSZ ; Set the initial stack pointer in task 0's R10.
        MOV R0, @TASK0+20
*
        LI R0, TASK1+TASKSZ ; Set the initial stack pointer in task 1's R10.
        MOV R0, @TASK1+20
*
        LI R1, TASK0        ; Set up the workspace pointers for the tasks.
        LI R4, TASK1
*
        LI R2, START        ; Both tasks start running at "START".
        MOV R2, R5
*
        LI R3, IMASK        ; Set the initial status flags for the two tasks.
        MOV R3, R6
*
        LI R0, MX0SND       ; Set up the I/O pointers for the tasks.
        MOV R0, @TASK0+TUARTO
        LI R0, MX0RCV
        MOV R0, @TASK0+TUARTI
        LI R0, MX0POL
        MOV R0, @TASK0+TUARTP
        LI R0, MX1SND
        MOV R0, @TASK1+TUARTO
        LI R0, MX1RCV
        MOV R0, @TASK1+TUARTI
        LI R0, MX1POL
        MOV R0, @TASK1+TUARTP
*
        CLR R0              ; Set R1 in the new task to the task identifier.
        MOV R0, @TASK0+2
        LI R0, 1
        MOV R0, @TASK1+2
*
* Detect cold vs warm start.  We expect to see the magic string "USAGI"
* in the TIMWP workspace on a warm start.
*
        MOV @TIMWP+8, R0
        CI R0, >5553        ; "US"
        JNE COLDST
        MOV @TIMWP+10, R0
        CI R0, >4147        ; "AG"
        JNE COLDST
        MOV @TIMWP+12, R0
        CI R0, >4900        ; "I" + NUL
        JNE COLDST
*
        CLR R0              ; Set R0 to zero to indicate a warm start.
GOSTRT  MOV R0, @TASK0
        MOV R0, @TASK1
*
* Yield to task 0 which will set the whole ball in motion.
*
        JMP YGO
*
COLDST  LI R0, >5553        ; "US"
        MOV R0, @TIMWP+8
        LI R0, >4147        ; "AG"
        MOV R0, @TIMWP+10
        LI R0, >4900        ; "I" + NUL
        MOV R0, @TIMWP+12
        LI R0, 1            ; Set R0 to 1 to indicate a cold start.
        JMP GOSTRT
*
********************************************************************************
*           XOP0 - Yield control to the other task in the system
********************************************************************************
*
YIELD   CI R13, TASK0       ; Were we running in task 0 or task 1?
        JNE YTASK1
        MOV R13, R1         ; Save task 0's details into R1..R3.
        MOV R14, R2
        MOV R15, R3
        MOV R4, R13         ; Prepare to switch to task 1.
        MOV R5, R14
        MOV R6, R15
        RTWP                ; Return back to where task 1 last yielded.
YTASK1  MOV R13, R4         ; Shift task 1's details into R4..R6.
        MOV R14, R5
        MOV R15, R6
YGO     MOV R1, R13         ; Prepare to switch to task 0.
        MOV R2, R14
        MOV R3, R15
        RTWP                ; Return back to where task 0 last yielded.
*
********************************************************************************
*           Get the identifier of the currently running task
********************************************************************************
*
XTASKID STWP R1             ; Use the workspace pointer to figure out
        CI R1, TASK0        ; which task is currently running.
        JNE TASKIS1
        CLR R1              ; Task 0 is currently running.
        B *R11
TASKIS1 LI R1, 1            ; Task 1 is currently running.
        B *R11
*
********************************************************************************
*                          MUX 0 UART handling
*
* The workspace for the MUX 0 UART interrupt is set up at reset time.
*
* R0        General purpose for use by the interrupt handler.
* R1        Offset into the receive buffer of where to add characters.
* R2        Offset into the receive buffer of where to remove characters.
* R3        Number of characters currently in the receive buffer.
* R4-R11    16 bytes of space for the receive buffer.
*
********************************************************************************
*
MX0PC   MOV @M0STAT, R0     ; Check the UART's receive status.
        ANDI R0, >0200      ; Is the DR signal raised?
        JNE MX0DONE         ; If it isn't set, then no byte ready.
        MOV @M0RERD, R0     ; Read the received byte into R0.
        CI R3, 16           ; Is the buffer full?
        JEQ MX0DONE         ; If it is full, then simply drop the character.
        MOVB R0,@MX0BUF(R1) ; Write the character to the receive buffer.
        INC R1              ; Increment the add buffer position.
        ANDI R1, 15         ; Wrap it around to the start.
        INC R3              ; Increment the number of bytes in the buffer.
MX0DONE MOV R0, @M0RSET     ; Clear the interrupt as we have handled it.
        RTWP                ; Return from interrupt.
*
* Get the next character in the receive buffer of the MUX 0 UART.
* The character is returned in the high byte of R1 with the
* low byte set to zero.  Or R1 is set to FFFF to indicate
* "no character available".  Destroys R3.
*
MX0RCV  INC @TASK0+TRANDH   ; Increment the random seed for task 0.
        MOV @MX0WP+6, R1    ; Does the buffer have characters?
        JEQ MX0NCH
        MOV @MX0WP+4, R3    ; Get the receive buffer remove position.
        MOVB @MX0BUF(R3),R1 ; Fetch the next character.
        INC R3              ; Increment the receive buffer remove position.
        ANDI R3, 15         ; Wrap it around to the start.
        MOV R3, @MX0WP+4    ; Write the position back to memory.
        DEC @MX0WP+6        ; One less character in the buffer.
        ANDI R1, >FF00      ; Set the low byte of R1 to zero.
        B *R11              ; Return to the caller.
MX0NCH  SETO R1             ; Set R1 to FFFF to mean "no character".
        B *R11              ; Return to the caller.
*
* Send a character via the MUX 0 UART.  The character is in the
* high byte of R1.  Destroys R0.  Will yield if the UART is not ready.
*
MX0YLD  XOP R11, 0          ; Yield control to the other task.
MX0SND  MOV @M0STAT, R0     ; Do we have a character available?
        ANDI R0, >0100      ; Check the THRE signal in the UART status.
        JNE MX0YLD          ; Loop back around until we can send.
        MOV R1, @M0THLO     ; Send the character.
        B *R11              ; Return to the caller.
*
* Poll for a character via the MUX 0 UART.  If a character is available,
* then return it in the high byte of R1 with the low byte set to zero.
* Otherwise FFFF in R1 if there is no character available.  The character
* is not removed from the receive buffer.
*
MX0POL  INC @TASK0+TRANDH   ; Increment the random seed for task 0.
        MOV @MX0WP+6, R1    ; Does the buffer have characters?
        JEQ MX0NCH
        MOV @MX0WP+4, R2    ; Get the receive buffer remove position.
        MOVB @MX0BUF(R2),R1 ; Fetch the next character.
        ANDI R1, >FF00      ; Set the low byte of R1 to zero.
        B *R11              ; Return to the caller.
*
********************************************************************************
*                          MUX 1 UART handling
********************************************************************************
*
MX1PC   MOV @M1STAT, R0     ; Check the UART's receive status.
        ANDI R0, >0200      ; Is the DR signal raised?
        JNE MX1DONE         ; If it isn't set, then no byte ready.
        MOV @M1RERD, R0     ; Read the received byte into R0.
        CI R3, 16           ; Is the buffer full?
        JEQ MX1DONE         ; If it is full, then simply drop the character.
        MOVB R0,@MX1BUF(R1) ; Write the character to the receive buffer.
        INC R1              ; Increment the add buffer position.
        ANDI R1, 15         ; Wrap it around to the start.
        INC R3              ; Increment the number of bytes in the buffer.
MX1DONE MOV R0, @M1RSET     ; Clear the interrupt as we have handled it.
        RTWP                ; Return from interrupt.
*
* Get the next character in the receive buffer of the MUX 1 UART.
* The character is returned in the high byte of R1 with the
* low byte set to zero.  Or R1 is set to FFFF to indicate
* "no character available".  Destroys R3.
*
MX1RCV  INC @TASK1+TRANDH   ; Increment the random seed for task 1.
        MOV @MX1WP+6, R1    ; Does the buffer have characters?
        JEQ MX1NCH
        MOV @MX1WP+4, R3    ; Get the receive buffer remove position.
        MOVB @MX1BUF(R3),R1 ; Fetch the next character.
        INC R3              ; Increment the receive buffer remove position.
        ANDI R3, 15         ; Wrap it around to the start.
        MOV R3, @MX1WP+4    ; Write the position back to memory.
        DEC @MX1WP+6        ; One less character in the buffer.
        ANDI R1, >FF00      ; Set the low byte of R1 to zero.
        B *R11              ; Return to the caller.
MX1NCH  SETO R1             ; Set R1 to FFFF to mean "no character".
        B *R11              ; Return to the caller.
*
* Send a character via the MUX 1 UART.  The character is in the
* high byte of R1.  Destroys R0.  Will yield if the UART is not ready.
*
MX1YLD  XOP R11, 0          ; Yield control to the other task.
MX1SND  MOV @M1STAT, R0     ; Do we have a character available?
        ANDI R0, >0100      ; Check the THRE signal in the UART status.
        JNE MX1YLD          ; Loop back around until we can send.
        MOV R1, @M1THLO     ; Send the character.
        B *R11              ; Return to the caller.
*
* Poll for a character via the MUX 1 UART.  If a character is available,
* then return it in the high byte of R1 with the low byte set to zero.
* Otherwise FFFF in R1 if there is no character available.  The character
* is not removed from the receive buffer.
*
MX1POL  INC @TASK1+TRANDH   ; Increment the random seed for task 1.
        MOV @MX1WP+6, R1    ; Does the buffer have characters?
        JEQ MX1NCH
        MOV @MX1WP+4, R2    ; Get the receive buffer remove position.
        MOVB @MX1BUF(R2),R1 ; Fetch the next character.
        ANDI R1, >FF00      ; Set the low byte of R1 to zero.
        B *R11              ; Return to the caller.
*
********************************************************************************
*                        Timer interrupt handling
********************************************************************************
*
TIMPC   INC R1              ; Increment the system tick value.
        MOV R1, @TIRSET     ; Hit the TIMER reset MMIO address.
        RTWP                ; Return from interrupt.
*
XSYSTICK
        MOV @TIMWP+2, R1    ; Read the R1 value out of the TIMWP workspace.
        B *R11              ; Return to the caller.
*
XDELAY  MOV @TIMWP+2, R2    ; Get the base time into R2.
DLYLP   XOP R11, 0          ; Yield to the other task while waiting.
        MOV @TIMWP+2, R3    ; How much time has elapsed so far?
        S R2, R3
        C R1, R3            ; Has the timeout expired?
        JH DLYLP            ; If not, go around again.
        B *R11
*
********************************************************************************
*                            Unused interrupts
********************************************************************************
*
UNUSPC  RTWP
*
********************************************************************************
*                          Character I/O routines
********************************************************************************
*
* Output the character in the high byte of R1 to the current task's UART.
*
XCHROUT STWP R3             ; Which task are we running as?
        MOV @TUARTO(R3), R3 ; Jump to either MX0SND or MX1SND.
        B *R3
*
* Output a string pointed to by R2 to the current task's UART.
*
XSTROUT DECT R10            ; Save R11 on the stack.
        MOV R11, *R10
        STWP R3             ; Which task are we running as?
        MOV @TUARTO(R3), R3 ; Get the address of either MX0SND or MX1SND.
STRLP   MOVB *R2+, R1       ; Get the next byte from the string.
        ANDI R1, >FF00      ; If the byte is zero, we are done.
        JEQ STRDONE
        BL *R3              ; Output the character.
        JMP STRLP           ; Back around for the next character.
STRDONE MOV *R10+, R11      ; Restore R11 from the stack and return.
        B *R11
*
* Wait for a character to become available on the current task's UART and
* return it in the high byte of R1.  The timeout is in R2.  R1 will be
* set to FFFF on timeout.
*
XCHRIN  DECT R10            ; Save R11, R4, and R5 on the stack.
        MOV R11, *R10
        DECT R10
        MOV R4, *R10
        DECT R10
        MOV R5, *R10
        STWP R5             ; Which task are we running as?
        MOV @TUARTI(R5), R5 ; Get the address of either MX0RCV or MX1RCV.
        MOV @TIMWP+2, R4    ; R4 is the start of the timeout period.
CHRILP  XOP R11, 0          ; Let the other task run for a bit.
        BL *R5              ; Try to get a character.
        CI R1, >FFFF        ; If not FFFF, then we have a character.
        JNE CHRGOT
        CI R2, 0            ; Timeout of 0 means check and return immediately.
        JEQ CHRNGOT
        CI R2, >FFFF        ; Timeout of FFFF means loop indefinitely.
        JEQ CHRILP
        MOV @TIMWP+2, R1    ; Check the timeout.
        S R4, R1
        C R2, R1            ; Has the timeout expired?
        JH CHRILP
CHRNGOT SETO R1             ; Set R1 to FFFF on timeout.
CHRGOT  MOV *R10+, R5       ; Restore R5, R4, and R11 from the stack and return.
        MOV *R10+, R4
        MOV *R10+, R11
        B *R11
*
* Sees if there is a character in the input buffer and returns it
* without removing it from the buffer.  The character is returned
* in the high byte of R1 with the low byte set to zero.  If there
* is no character available, R1 is set to FFFF.
*
XCHRPOLL
        STWP R3             ; Which task are we running as?
        MOV @TUARTP(R3), R3 ; Jump to either MX0POL or MX1POL.
        B *R3
*
********************************************************************************
*                             Printer support
********************************************************************************
*
* Prints the character in the high byte of R1 to the printer.  Returns 0 in
* R1 if the character was sent or FFFF if the printer is out of paper.
*
XPRCHR  ; TODO
        CLR R1
        B *R11
*
********************************************************************************
*                          Line input and editing
********************************************************************************
*
* Gets a line of input into the task specific line buffer from the UART
* associated with the current task.  The line will be NUL-terminated.
* On entry, R1 is the prompt character to display, or zero for no prompt.
*
* On exit, R1 will point to the task-specific line buffer or R1 will be
* set to zero if the BREAK key was pressed.  Maximum of 127 characters
* in a line, plus a NUL.
*
XGETLN  DECT R10            ; Save callee-saved registers on the stack.
        MOV R11, *R10
        DECT R10
        MOV R4, *R10        ; R4 points to the start of the line buffer.
        DECT R10
        MOV R5, *R10        ; R5 points to the end of the line buffer - 1.
        DECT R10
        MOV R6, *R10        ; R6 points to the current line buffer position.
*
        STWP R4             ; Find the task-specific line buffer.
        AI R4, TASKSZ
        MOV R4, R6
        MOV R4, R5
        AI R5, 127
*
        CI R1, 0            ; If R1 is not zero, then print the prompt.
        JEQ GLLOOP
        BL @XCHROUT
*
GLLOOP  SETO R2             ; Timeout = FFFF, which means infinite.
        BL @XCHRIN          ; Get the next character.
        CI R1, >0800        ; Backspace or DEL?
        JEQ GLBS
        CI R1, >7F00
        JEQ GLBS
        CI R1, >0D00        ; CR or LF?
        JEQ GLDONE
        CI R1, >0A00
        JEQ GLDONE
        CI R1, >0300        ; CTRL-C?
        JEQ GLBREAK
        CI R1, >2000        ; Printable ASCII or a control character?
        JL GLLOOP           ; Ignore all other control characters.
*
        C R6, R5            ; If the line is full, do nothing.
        JEQ GLLOOP
        MOVB R1, *R6+       ; Write the character to the line buffer
        BL @XCHROUT         ; and echo the character.
        JMP GLLOOP          ; Back for more!
*
GLBS    C R6, R4            ; Are we already at the start of the line?
        JEQ GLLOOP          ; If we are, cannot backspace from here.
        DEC R6              ; Move back one position in the line.
        BL @XPRBS           ; Print BS-SP-BS to erase the last character.
        JMP GLLOOP
*
GLDONE  BL @XCRLF           ; Print a CRLF at the end of the line.
        CLR R0              ; NUL-terminate the line.
        MOVB R0, *R6
        MOV R4, R1          ; Point R1 to the start of the line buffer.
GLRET   MOV *R10+, R6       ; Restore registers from the stack and return.
        MOV *R10+, R5
        MOV *R10+, R4
        MOV *R10+, R11
        B *R11
*
GLBREAK BL @XCTRLC          ; Print ^C and a CRLF.
        CLR R1              ; Clear the entire line.
        MOVB R1, *R4
        JMP GLRET           ; Return with R1 = zero to indicate BREAK.
*
* Gets a line of input and converts it to upper case.
*
XGETLNU DECT R10            ; Save R11 on the stack.
        MOV R11, *R10
        BL @XGETLN          ; Get the line.
        CI R1, 0            ; Nothing further to do on a break.
        JEQ GLUDONE
        MOV R1, R2
GLULP   MOVB *R2, R0        ; Are we at the end of the line?
        JEQ GLUDONE
        ANDI R0, >FF00
        CI R0, >2200        ; Double quote?
        JEQ GLUQUOT
        CI R0, >6100        ; Lower case?
        JL GLUNXT
        CI R0, >7B00
        JHE GLUNXT
        ANDI R0, >5F00      ; Convert to upper case.
GLUNXT  MOVB R0, *R2+
        JMP GLULP
GLUQUOT INC R2              ; Skip the quote.
GLULP2  MOVB *R2+, R0       ; Search for the end of the quoted section.
        JEQ GLUDONE
        ANDI R0, >FF00
        CI R0, >2200
        JNE GLULP2
        JMP GLULP
GLUDONE MOV *R10+, R11      ; Restore R11 and return.
        B *R11
*
********************************************************************************
*                         Random number generation
********************************************************************************
*
* Generates a random 32-bit number in R1 (high word) and R2 (low word).
* The high bits are more random than the low bits.
*
* RNG constants for m = 2^32 from this document:
* https://www.ams.org/journals/mcom/1999-68-225/S0025-5718-99-00996-5/S0025-5718-99-00996-5.pdf
*
*   seed = (a * seed + c) mod 2^32
*   a = 2891336453 = 0xAC564B05
*   c = 31415 (any odd value will do for c)
*
XRANDOM DECT R10            ; Save R4 and R5 on the stack.
        MOV R4, *R10
        DECT R10
        MOV R5, *R10
        STWP R5             ; Which task are we running as?
        MOV @TRANDH(R5), R0 ; Load the existing seed value into R0:R2.
        MOV @TRANDL(R5), R2
        MOV R0, R3
        MPY @RLIT1, R3      ; R3:R4 = R3 * 0xAC56, only need R4.
        MPY @RLIT2, R0      ; R0:R1 = R0 * 0x4B05, only need R1.
        MPY @RLIT2, R2      ; R2:R3 = R2 * 0x4B05, need both.
        A R2, R1            ; Add R4 and R2 to R1 for the high byte.
        A R4, R1            ; R1:R3 now is equal to seed * 0xAC564B05.
        A @RLIT3, R3        ; Add c = 31415 to R3.
        JNC RAND1
        INC R1              ; Carry out from R3 into R1.
RAND1   MOV R1, @TRANDH(R5) ; Write R1:R3 back to the seed.
        MOV R3, @TRANDL(R5)
        MOV R3, R2          ; Put the final result into R1:R2 for the caller.
        MOV *R10+, R5       ; Restore R4 and R5 from the stack.
        MOV *R10+, R4
        B *R11              ; Return to the caller.
RLIT1   DATA >AC56
RLIT2   DATA >4B05
RLIT3   DATA 31415
*
********************************************************************************
*                           Utility subroutines
********************************************************************************
*
* Prints CRLF.
*
XCRLF   LI R2, MCRLF
        B @XSTROUT
*
* Prints "^C" and a CRLF.
*
XCTRLC  LI R2, MCTRLC
        B @XSTROUT
*
* Prints backspace, space, backspace.
*
XPRBS   LI R2, MBS
        B @XSTROUT
*
MCTRLC  TEXT '^C'
MCRLF   DATA >0D0A
        DATA >0000
MBS     DATA >0820
        DATA >0800
*
* Prints R1 in hexadecimal.
*
XPRHEX  DECT R10            ; Save R11 and R1 on the stack.
        MOV R11, *R10
        DECT R10
        MOV R1, *R10
        SRL R1, 12          ; Print the first digit.
        MOVB @HEXDIG(R1), R1
        BL @CHROUT
        MOV *R10, R1        ; Print the second digit.
        SWPB R1
        ANDI R1, >000F
        MOVB @HEXDIG(R1), R1
        BL @CHROUT
        MOV *R10, R1        ; Print the third digit.
        SRL R1, 4
        ANDI R1, >000F
        MOVB @HEXDIG(R1), R1
        BL @CHROUT
        MOV *R10+, R1       ; Print the fourth digit.
        ANDI R1, >000F
        MOVB @HEXDIG(R1), R1
        MOV *R10+, R11
        B @CHROUT
HEXDIG  TEXT '0123456789ABCDEF'
*
* Prints R1 in decimal.  If R2 is zero, then R1 is unsigned.
* Otherwise the sign is determined from R1.
*
XPRDEC  DECT R10            ; Save R11 and R1 on the stack.
        MOV R11, *R10
        DECT R10
        MOV R1, *R10
        AI R10, >FFF6       ; Reserve 5 words on the stack as a buffer.
        CI R2, 0            ; Is the value signed or unsigned?
        JEQ PRDECU
        CI R1, >8000
        JL PRDECU
        NEG R1              ; Value is negative, flip it to positive.
        MOV R1, @R10(10)
        LI R1, >2D00        ; Print the minus sign.
        BL @XCHROUT
PRDECU  MOV @10(R10), R1    ; Extract the digits using repeated division
        CLR R0              ; by powers of 10.
        DIV @VAL10K, R0
        MOV R0, *R10
        CLR R0
        DIV @VAL1K, R0
        MOV R0, @2(R10)
        CLR R0
        DIV @VAL100, R0
        MOV R0, @4(R10)
        CLR R0
        DIV @VAL10, R0
        MOV R0, @6(R10)
        MOV R1, @8(R10)
*
        MOV *R10, R1        ; Strip leading zeroes and print remaining digits.
        JNE PRDEC5
        MOV @2(R10), R1
        JNE PRDEC4
        MOV @4(R10), R1
        JNE PRDEC3
        MOV @6(R10), R1
        JNE PRDEC2
        JMP PRDEC1
*
PRDEC5  MOV *R10, R1
        BL @PRDIG
PRDEC4  MOV @2(R10), R1
        BL @PRDIG
PRDEC3  MOV @4(R10), R1
        BL @PRDIG
PRDEC2  MOV @6(R10), R1
        BL @PRDIG
PRDEC1  MOV @8(R10), R1
        BL @PRDIG
*
        AI R10, 12          ; Pop the stack frame and return to the caller.
        MOV *R10+, R11
        B *R11
VAL10K  DATA 10000
VAL1K   DATA 1000
VAL100  DATA 100
VAL10   DATA 10
*
PRDIG   MOVB @HEXDIG(R1), R1
        B @XCHROUT
*
********************************************************************************
*                           Ends the current task
********************************************************************************
*
XENDTASK
        STWP R10            ; Unwind the stack.
        AI R10, TASKSZ
        BL @XTASKID         ; Get the task identifier into R1.
        CLR R0              ; R0 clear to indicate a warm start.
        B @START            ; Jump back to START to restart the task.
