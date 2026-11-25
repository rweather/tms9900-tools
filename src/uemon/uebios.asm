********************************************************************************
*          BIOS for the Usagi Electric TMS9900 Homebrew Mini Computer
********************************************************************************
*
********************************************************************************
*         Allocate space in RAM for interrupts and control structures
*                     Total: 512 bytes of reserved RAM
********************************************************************************
*
        RORG >1000      ; RAM start
RSTWP   BSS 32          ; Set aside 32 bytes/16 words for primary workspace
LV1WP   BSS 32          ; Next 32 bytes for level 1 interrupt workspace
TAPWP   BSS 32          ; Next 32 bytes for tape drive interrupt workspace
MX0WP   BSS 32          ; Next 32 bytes for MUX 0 interrupt workspace
MX1WP   BSS 32          ; Next 32 bytes for MUX 1 interrupt workspace
TIMWP   BSS 32          ; Next 32 bytes for TIMER based interrupt workspace
LV6WP   BSS 32          ; Next 32 bytes for level 6 interrupt workspace
LV7WP   BSS 32          ; Next 32 bytes for level 7 interrupt workspace
TASK0   BSS 128         ; Workspace, control words, and stack for task 0.
TASK1   BSS 128         ; Workspace, control words, and stack for task 1.
TASKSZ  EQU 128         ; Size of a task structure.
*
* User RAM starts at address 1200 (hex).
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
*            Define the Workspaces and PC for the Interrupt Levels             *
********************************************************************************
*
        RORG >0000
        DATA RSTWP      ; Reset Level / Primary interrupt
        DATA RSTPC
        DATA LV1WP      ; Interrupt Level 1 interrupt
        DATA LV1PC
        DATA TAPWP      ; Tape drive interrupt
        DATA TAPPC
        DATA MX0WP      ; MUX 0 UART interrupt
        DATA MX0PC
        DATA MX1WP      ; MUX 1 UART interrupt
        DATA MX1PC
        DATA TIMWP      ; Timer Based interrupt
        DATA TIMPC
        DATA LV6WP      ; Interrupt Level 6 interrupt
        DATA LV6PC
        DATA LV7WP      ; Interrupt Level 7 interrupt
        DATA LV7PC
*
********************************************************************************
*                        Define the XOP vectors
*
* XOP0 yields control to the other task.  Use as follows:
*
*       XOP R11, 0
*
********************************************************************************
*
        RORG >0040
        DATA RSTWP
        DATA YIELD
*
********************************************************************************
*       Defined entry points to access BIOS features from user programs
*
* These entry points are accessed from user code with the "BL" instruction.
* For example, "BL @>0080" will output the character in the high byte of R0
* to the terminal associated with the current task (MUX 0 UART or MUX 1 UART).
*
* BIOS routines assign the workspace registers as follows:
*
*       R0-R9   General purpose
*       R10     Stack pointer, grows downwards in memory
*       R11     Link register for subroutine calls.  Must be saved on the
*               stack if the subroutine calls other subroutines.
*       R12     Reserved for CRU addressing
*       R13     Saved WP for context switching
*       R14     Saved PC for context switching
*       R15     Saved ST for context switching
*
* BIOS routines may destroy R0 to R3 to perform their assigned task.
* All other registers will be preserved.
*
* CHROUT (0080)
*       Outputs the character in the high byte of R1 to the UART
*       associated with the current task.
* STROUT (0082)
*       Outputs the NUL-terminated string that is pointed to by R2 to the
*       UART associated with the current task.
* CHRIN (0084)
*       Waits for an ASCII character from the UART associated with the
*       current task.  The character is returned in the high byte of R1
*       with the low byte set to FF.
* CHRINT (0086)
*       Waits for a character like CHRIN, but will time out after R2
*       system ticks.  On timeout, R1 will be set to zero.  A timeout
*       value of zero in R2 indicates to check for a character and
*       return immediately (poll only).
* CHRPOLL (0088)
*       Sees if there is a character in the input buffer and returns it
*       without removing it from the buffer.  The character is returned
*       in the high byte of R1 with the low byte set to a non-zero value.
*       If there is no character available, R1 is set to zero.
* PRCHR (008A)
*       Prints the character in the high byte of R1 to the printer.
*       Returns 0 in R1 if the character was sent or FFFF if the
*       printer is out of paper.
* ENDTASK (008C)
*       Ends the current task, unwinds the stack, and returns to START.
* SYSTICK (008E)
*       Returns the value of the 16-bit system tick timer in R1.
*       The system tick timer counts the number of timer interrupts
*       that have occurred since system reset.  Wraps around every
*       17 minutes or so, so timeouts should be less than that.
* GETLN (0090)
*       Gets a line of input from the UART associated with the current task,
*       including line editing.  On entry, R1 should point at the buffer to
*       fill with the line.  R2 should be the maximum number of characters
*       to put in the buffer, including the terminating NUL.  On exit, R1
*       will be non-zero for a new line, or zero if the BREAK key was pressed.
* TASKID (0092)
*       Returns the number of the current task (0 or 1) in R1.  This can
*       be helpful when a task needs to allocate task-specific memory
*       for multiple instances of the same code.
* RANDOM (0094)
*       Generates a 32-bit random number for the current task.  The random
*       number seed is incremented by UART input in the current task to
*       provide some amount of randomness while waiting for input.  The
*       random value is returned in R1 (high word) and R2 (low word).
*       The high bits are more random than the low bits.
*
********************************************************************************
*
            RORG >0080
* Pre-defined BIOS entry points.
CHROUT      DATA XCHROUT        ; 0080
STROUT      DATA XSTROUT        ; 0082
CHRIN       DATA XCHRIN         ; 0084
CHRINT      DATA XCHRINT        ; 0086
CHRPOLL     DATA XCHRPOLL       ; 0088
PRCHR       DATA XPRCHR         ; 008A
ENDTASK     DATA XENDTASK       ; 008C
SYSTICK     DATA XSYSTICK       ; 008E
GETLN       DATA XGETLN         ; 0090
TASKID      DATA XTASKID        ; 0092
RANDOM      DATA XRANDOM        ; 0094
* Reserved BIOS entry points for future use.  Currently they do nothing.
            DATA RESERV         ; 0096
            DATA RESERV         ; 0098
            DATA RESERV         ; 009A
            DATA RESERV         ; 009C
            DATA RESERV         ; 009E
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
        LI R1, TASK1+TASKSZ-LV1WP-2
RSTCLR  MOV R0, @LV1WP(R1)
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
* TODO: Detect cold vs warm start.
        CLR R0              ; Set R0 in the new task to indicate if we
        MOV R0, @TASK0      ; have a warm start (0) or cold start (FFFF).
        MOV R0, @TASK1
*
        CLR R0              ; Set R1 in the new task to the task identifier.
        MOV R0, @TASK0+2
        LI R0, 1
        MOV R0, @TASK1+2

*
* Yield to task 0 which will set the whole ball in motion.
*
        JMP YGO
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
        ANDI R0, >0200      ; Is the DR bit set?
        JEQ MX0DONE         ; If it isn't set, then no byte ready.
        MOV @M0RERD, R0     ; Read the received byte into R0.
        CI R3, 16           ; Is the buffer full?
        JEQ MX0DONE         ; If it is full, then simply drop the character.
        MOVB R0,@MX0BUF(R1) ; Write the character to the receive buffer.
        INC R1              ; Increment the add buffer position.
        ANDI R1, 15         ; Wrap it around to the start.
        INC R3              ; Increment the number of bytes in the buffer.
MX0DONE RTWP                ; Return from interrupt.
*
* Get the next character in the receive buffer of the MUX 0 UART.
* The character is returned in the high byte of R1 with the
* low byte set to a non-zero value.  Or R1 is set to zero to indicate
* "no character available".  Destroys R2.
*
MX0RCV  INC @TIMWP+4        ; Increment the random seed for task 0.
        MOV @MX0WP+6, R1    ; Does the buffer have characters?
        JEQ MX0NCH
        MOV @MX0WP+4, R2    ; Get the receive buffer remove position.
        MOVB @MX0BUF(R2),R1 ; Fetch the next character.
        INC R2              ; Increment the receive buffer remove position.
        ANDI R2, 15         ; Wrap it around to the start.
        MOV R2, @MX0WP+4    ; Write the position back to memory.
        DEC @MX0WP+6        ; One less character in the buffer.
        ORI R1, >00FF       ; Set the low byte of R1 to non-zero.
MX0NCH  B *R11              ; Return to the caller.
*
* Send a character via the MUX 0 UART.  The character is in the
* high byte of R1.  Destroys R0.  Will yield if the UART is not ready.
*
MX0YLD  XOP R11, 0          ; Yield control to the other task.
MX0SND  MOV @M0STAT, R0     ; Do we have a character available?
        ANDI R0, >0100      ; Check the THRE bit in the UART status.
        JEQ MX0YLD          ; Loop back around until we can send.
        MOV R1, @M0THLO     ; Send the character.
        B *R11              ; Return to the caller.
*
* Poll for a character via the MUX 0 UART.  If a character is available,
* then return it in the high byte of R1 with the low byte non-zero.
* Otherwise zero in R1 if there is no character available.  The character
* is not removed from the receive buffer.
*
MX0POL  INC @TIMWP+4        ; Increment the random seed for task 0.
        MOV @MX0WP+6, R1    ; Does the buffer have characters?
        JEQ MX0NPOL
        MOV @MX0WP+4, R2    ; Get the receive buffer remove position.
        MOVB @MX0BUF(R2),R1 ; Fetch the next character.
        ORI R1, >00FF       ; Set the low byte of R1 to non-zero.
MX0NPOL B *R11              ; Return to the caller.
*
********************************************************************************
*                          MUX 1 UART handling
********************************************************************************
*
MX1PC   MOV @M1STAT, R0     ; Check the UART's receive status.
        ANDI R0, >0200      ; Is the DR bit set?
        JEQ MX1DONE         ; If it isn't set, then no byte ready.
        MOV @M1RERD, R0     ; Read the received byte into R0.
        CI R3, 16           ; Is the buffer full?
        JEQ MX1DONE         ; If it is full, then simply drop the character.
        MOVB R0,@MX1BUF(R1) ; Write the character to the receive buffer.
        INC R1              ; Increment the add buffer position.
        ANDI R1, 15         ; Wrap it around to the start.
        INC R3              ; Increment the number of bytes in the buffer.
MX1DONE RTWP                ; Return from interrupt.
*
* Get the next character in the receive buffer of the MUX 1 UART.
* The character is returned in the high byte of R1 with the
* low byte set to a non-zero value.  Or R1 is set to zero to indicate
* "no character available".  Destroys R2.
*
MX1RCV  INC @TIMWP+8        ; Increment the random seed for task 1.
        MOV @MX1WP+6, R1    ; Does the buffer have characters?
        JEQ MX1NCH
        MOV @MX1WP+4, R2    ; Get the receive buffer remove position.
        MOVB @MX1BUF(R1),R1 ; Fetch the next character.
        INC R2              ; Increment the receive buffer remove position.
        ANDI R2, 15         ; Wrap it around to the start.
        MOV R2, @MX1WP+4    ; Write the position back to memory.
        DEC @MX1WP+6        ; One less character in the buffer.
        ORI R1, >00FF       ; Set the low byte of R1 to non-zero.
MX1NCH  B *R11              ; Return to the caller.
*
* Send a character via the MUX 1 UART.  The character is in the
* high byte of R1.  Destroys R0.  Will yield if the UART is not ready.
*
MX1YLD  XOP R11, 0          ; Yield control to the other task.
MX1SND  MOV @M1STAT, R0     ; Do we have a character available?
        ANDI R0, >0100      ; Check the THRE bit in the UART status.
        JEQ MX1YLD          ; Loop back around until we can send.
        MOV R1, @M1THLO     ; Send the character.
        B *R11              ; Return to the caller.
*
* Poll for a character via the MUX 1 UART.  If a character is available,
* then return it in the high byte of R1 with the low byte non-zero.
* Otherwise zero in R1 if there is no character available.  The character
* is not removed from the receive buffer.
*
MX1POL  INC @TIMWP+4        ; Increment the random seed for task 1.
        MOV @MX1WP+6, R1    ; Does the buffer have characters?
        JEQ MX1NPOL
        MOV @MX1WP+4, R2    ; Get the receive buffer remove position.
        MOVB @MX1BUF(R2),R1 ; Fetch the next character.
        ORI R1, >00FF       ; Set the low byte of R1 to non-zero.
MX1NPOL B *R11              ; Return to the caller.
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
********************************************************************************
*                         Random number generation
********************************************************************************
*
* Generates a random 32-bit number in R1 (high word) and R2 (low word).
* The high bits are more random than the low bits.
*
* RNG constants from here for m = 2^32:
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
*                            Unused interrupts
********************************************************************************
*
LV1PC
TAPPC
LV6PC
LV7PC   RTWP
*
********************************************************************************
*                          Character I/O routines
********************************************************************************
*
* Output the character in the high byte of R1 to the current task's UART.
*
XCHROUT STWP R3             ; Which task are we running as?
        B @TUARTO(R3)       ; Jump to either MX0SND or MX1SND.
*
* Output a string pointed to by R2 to the current task's UART.
*
XSTROUT DECT R10            ; Save R11 on the stack.
        MOV R11, *R10
        STWP R3             ; Which task are we running as?
STRLP   MOVB *R2+, R1       ; Get the next byte from the string.
        ANDI R1, >FF00      ; If the byte is zero, we are done.
        JEQ STRDONE
        BL @TUARTO(R3)      ; Write the character with either MX0SND or MX1SND.
        JMP STRLP           ; Back around for the next character.
STRDONE MOV *R10+, R11      ; Restore R11 from the stack and return.
        B *R11
*
* Wait for a character to become available on the current task's UART and
* return it in the high byte of R1.
*
XCHRIN  DECT R10            ; Save R11 on the stack.
        MOV R11, *R10
        STWP R3             ; Which task are we running as?
CHRILP  BL @TUARTI(R3)      ; Try to get a character with MX0RCV or MX1RCV.
        JNE CHRGOT          ; If non-zero, then we have a character.
        XOP R11, 0          ; Yield to the other task while we are waiting.
        JMP CHRILP          ; Try again.
CHRGOT  MOV *R10+, R11      ; Restore R11 from the stack and return.
        B *R11
*
XCHRINT JMP XCHRIN          ; TODO: Handle timeouts.
*
* Sees if there is a character in the input buffer and returns it
* without removing it from the buffer.  The character is returned
* in the high byte of R1 with the low byte set to a non-zero value.
* If there is no character available, R1 is set to zero.
*
XCHRPOLL
        STWP R3             ; Which task are we running as?
        B @TUARTP(R3)       ; Jump to either MX0POL or MX1POL.
*
********************************************************************************
*                             Printer support
********************************************************************************
*
* Prints the character in the high byte of R1 to the printer.  Returns 0 in
* R1 if the character was sent or FFFF if the printer is out of paper.
*
XPRCHR  ; TODO
        B *R11
*
********************************************************************************
*                          Line input and editing
********************************************************************************
*
XGETLN  ; TODO
        B *R11
*
********************************************************************************
*                           Ends the current task
********************************************************************************
*
XENDTASK
        STWP R10            ; Unwind the stack.
        AI R10, TASKSZ
        BL @TASKID          ; Get the task identifier into R1.
        CLR R0              ; R0 clear to indicate a warm start.
        B @XSTART           ; Jump back to START to restart the task.
XSTART  DATA START
