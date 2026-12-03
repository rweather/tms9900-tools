        TITL 'UEMON'
********************************************************************************
*     Machine monitor for the Usagi Electric TMS9900 Homebrew Mini Computer
********************************************************************************
*
* Copy in the BIOS code to provide the hardware facilities.
*
        COPY 'uebios.asm'
*
* Location of the cartridge ROM in memory.
*
CART    EQU >D000
*
* Set the prompt character for the machine monitor.
*
PROMPT  EQU >5C00           ; Backslash.
*
* Entry point to the machine monitor.  Inside the monitor, registers
* are assigned as follows:
*
*   R0,R2,R3    General purpose
*   R4          Last address that was modified or displayed plus 1
*   R5          Ending address for the current "D" command
*   R6          Address for the last "G" command
*   R7          Points into the current line for parsing it
*
START   LI R1, PROMPT
        BL @GETLNU          ; Get a line of input and convert to upper case.
        CI R1, 0            ; R1 = 0 if the user pressed CTRL-C.
        JEQ START
        MOV R1, R7
*
        BL @SKIPWS          ; Skip whitespace.
        CI R0, 0            ; Are we at the end of the line?
        JEQ START           ; If so, nothing further to do.
*
        CI R0, >4D00        ; 'M' command?
        JEQ MEM    
        CI R0, >4400        ; 'D' command?
        JEQ DISPLAY
        CI R0, >4700        ; 'G' command?
        JEQ GO
        CI R0, >4C00        ; 'L' command?
        JEQ LIST
        CI R0, >4200        ; 'B' command?
        JEQ BCART
        CI R0, >5200        ; 'R' command?
        JEQ GENRAND
*
* Unknown command, print help.
*
        LI R2, HELP
        BL @STROUT
        JMP START           ; Back around for the next command.
*
* Show/modify memory.
*
MEM     BL @GETHEX          ; Get the address to start modifying at.
        CI R3, >FFFF        ; Reuse the previous R4 address if none provided.
        JEQ MEM2
        ANDI R2, >FFFE      ; Convert into a word-aligned address.
        MOV R2, R4
MEM2    BL @GETHEX          ; Do we have another word?
        CI R3, >FFFF        ; If we do, then modify directly without prompting.
        JEQ MEM3
        BL @DIRMOD
        JMP START
MEM3    B @SHOWMOD          ; Interactive show/modify.
*
* Display memory.
*
DISPLAY BL @GETHEX          ; Get the address to start displaying at.
        CI R3, >FFFF        ; If no address supplied, then display next 256.
        JEQ DISP256
        ANDI R2, >FFFE      ; Convert into a word-aligned address.
        MOV R2, R4
        MOVB *R7+, R0       ; Is the leading address followed by a comma?
        ANDI R0, >FF00
        CI R0, >2C00
        JNE DISP256         ; If not, display 256 bytes starting at R4.
        BL @GETHEX          ; Get the ending address to display.
        CI R3, >FFFF        ; If no ending address, display 256 instead.
        JEQ DISP256
        ANDI R2, >FFFE      ; Convert into a word-aligned address.
        MOV R2, R5          ; and put the ending address in R5.
        B @DISPMEM
DISP256 MOV R4, R5          ; Ending address is 254 bytes on from starting
        AI R5, 254          ; which accounts for word-alignment.
        B @DISPMEM
*
* Start executing code at an address.
*
GO      BL @GETHEX          ; Get the address to jump to.
        CI R3, >FFFF        ; If no address, then use the previous address.
        JEQ GOPREV
        MOV R2, R6
GOPREV  LI R11, ENDTASK     ; Jump to ENDTASK if the user's code returns.
        B *R6               ; Jump to the user's code.
*
* Disassembly listing command.
*
LIST    B @DISASM
*
* Boot the code in the cartridge ROM at D000.
*
* The first 6 bytes of the cartridge ROM must be "USAGI" and a NUL.
* This is used to detect if the cartridge is plugged in or not.
*
BCART   MOV @CART, R0
        CI R0, >5553        ; "US"
        JNE NOCART
        MOV @CART+2, R0
        CI R0, >4147        ; "AG"
        JNE NOCART
        MOV @CART+4, R0
        CI R0, >4900        ; "I" + NUL
        JNE NOCART
        LI R11, ENDTASK     ; Jump to ENDTASK if the cartridge code returns.
        B @CART+6           ; Jump to the cartridge ROM code.
NOCART  LI R2, MNOCART
        BL @STROUT
        JMP START
MNOCART TEXT 'No cartridge detected'
        BYTE >0D, >0A, >00
*
* Generate a random number.
*
GENRAND BL @RANDOM
        MOV R2, R8
        BL @PRHEX
        MOV R8, R2
        BL @PRHEX
        BL @CRLF
        B @START
*
* Process a breakpoint "XOP src, 1" instruction.
*
BRKPT   RTWP                ; Does nothing at the moment.
*
* Show or modify memory interactively.
*
SHOWMOD MOV R4, R1          ; Print the current address.
        BL @PRHEX
        LI R2, MCOLSPC      ; Followed by a colon and a space.
        BL @STROUT
        MOV *R4, R1
        BL @PRHEX           ; Print the word (or padded byte).
        LI R2, MMINSPC      ; Print "- " to prompt for a new value.
        BL @STROUT
        LI R1, 0            ; Prompt for a modification value or values.
        BL @GETLNU
        CI R1, 0            ; Did the user press CTRL-C?
        JEQ SHOWEX          ; Exit show/modify mode if they did.
        MOV R1, R7
        BL @GETHEX          ; Do we have words to do the modification?
        CI R3, >FFFF        ; If not, exit show/modify mode.
        JEQ SHOWEX
        BL @DIRMOD          ; Make the modifications.
        JMP SHOWMOD         ; Display the next word and continue.
*
SHOWEX  B @START
*
MCOLSPC TEXT ': '
        DATA 0
MMINSPC TEXT '- '
        DATA 0
*
* Direct modification of words in memory, with the first word in R2
* and the address to modify in R4.
*
DIRMOD  DECT R10            ; Save R11 on the stack.
        MOV R11, *R10
DIRMOD2 MOV R2, *R4+        ; Write a complete word.
        BL @GETHEX          ; Do we have more words to write?
        CI R3, >FFFF
        JNE DIRMOD2
        MOV *R10+, R11      ; Return to the caller.
        B *R11
*
* Display the memory contents between addresses R4 and R5 inclusive.
*
DISPMEM MOV R4, R1          ; Print the address for this line.
        BL @PRHEX
        LI R1, >3A00        ; Print a colon.
        BL @CHROUT
DISPW   LI R1, >2000        ; Print a space before the next word.
        BL @CHROUT
        MOV *R4+, R1        ; Get the next word and print it.
        BL @PRHEX
        C R4, R5            ; Have we passed the ending address?
        JH DISPEND
        MOV R4, R0          ; Check for 16-byte alignment on the next address.
        ANDI R0, >000F
        JNE DISPW           ; If not aligned, print another word on this line.
        BL @CRLF            ; Print CRLF at the end of the line.
        BL @PAUSE           ; Allow the user to pause or break the listing.
        JMP DISPMEM
DISPEND BL @CRLF            ; Terminate the final display line with a CRLF.
        B @START
*
********************************************************************************
*                              Disassembler
********************************************************************************
*
* Handle the 'L' command for producing a disassembly listing.
*
DISASM  BL @GETHEX          ; Get the address to start listing at.
        CI R3, >FFFF        ; If no address, keep listing from previous R4.
        JEQ DISASM1
        ANDI R2, >FFFE      ; Make sure the address is even.
        MOV R2, R4
DISASM1 MOVB *R7+, R0       ; Is the address followed by a comma?
        ANDI R0, >FF00
        CI R0, >2C00
        JNE DISASM3
        BL @GETHEX          ; Get the ending address into R5.
        ANDI R2, >FFFE
        MOV R2, R5
DISASM2 BL @DISINSN         ; Disassemble the next instruction.
        BL @PAUSE           ; Let the user stop the listing with CTRL-C.
        C R4, R5            ; Have we passed the ending address?
        JLE DISASM2         ; If not, go do some more instructions.
        B @START
DISASM3 LI R9, 20           ; List 20 instructions and then stop.
DISASM4 BL @DISINSN         ; Disassemble the next instruction.
        BL @PAUSE           ; Let the user stop the listing with CTRL-C.
        DEC R9              ; All 20 lines done yet?
        JNE DISASM4         ; If not, go do some more instructions.
        B @START
*
* Disassemble the instruction at R4 in memory.  Advances R4 to the
* next instruction on exit.
*
DISINSN DECT R10            ; Push R11 on the stack.
        MOV R11, *R10
        MOV R4, R1          ; Print the address of the instruction.
        BL @PRHEX
        LI R2, MCOLSPC      ; Followed by a colon and a space.
        BL @STROUT
        MOV *R4+, R8        ; Fetch the instruction opcode into R8.
        MOV R8, R1          ; Print the instruction opcode.
        BL @PRHEX
        LI R1, >2000        ; Followed by a space.
        BL @CHROUT
*
        LI R7, OPTAB        ; Search the opcode table for the instruction.
OPFIND  MOV *R7, R0         ; Opcode number from the table.
        MOV @2(R7), R2      ; Operand mask from the table.
        SZC R2, R0          ; AND off the operand bits.
        MOV R8, R3
        SZC R2, R3
        C R0, R3            ; Have we found the opcode we want?
        JEQ OPFOUND
        JL NODIS            ; If R0 is less than R3, then we passed the opcode.
        AI R7, 8            ; Skip forward to the next opcode in the table.
        CI R7, OPEND
        JNE OPFIND
*
NODIS   LI R7, OPEND        ; Use the DATA fallback at the end of the table.
*
OPFOUND MOV *R7, R2         ; Get the operand type code.
        ANDI R2, >000F
        CI R2, >000F        ; Operand type F means "opcode not recognized".
        JEQ OPDATA
        SLA R2, 1
        MOV @OPHAND(R2), R0 ; Jump to the operand handler.
        B *R0
*
OPDATA  LI R2, MBLANK2
        BL @STROUT
        LI R2, MDATA        ; Print "DATA" for unknown opcodes.
        BL @STROUT
        MOV R8, R1
        BL @PRHEX
*
DISEND  MOV *R10+, R11      ; Pop R11 from the stack, print CRLF, and return.
        B @CRLF
*
MBLANK2 TEXT '    '         ; 10 spaces to blank out two instruction words.
MBLANK  TEXT '     '        ; 6 spaces to blank out one instruction word.
MBLANK0 TEXT ' '            ; 1 space for no instruction word blanking.
        BYTE 0
MDATA   TEXT 'DATA >'
        BYTE 0
MCOMMA  TEXT ', '
        BYTE 0
*
* Operand type handlers for disassembly.  Registers on entry to each handler:
*
*   R4      Address of the PC just after the first instruction word
*   R7      Points to the instruction details in the opcode table
*   R8      First instruction word
*
OPHAND  DATA TDUALSD        ; Addressing modes for both source and destination.
        DATA TDUALS         ; Addressing modes for source only.
        DATA TSRC           ; Single source operand.
        DATA TCSRC          ; Single source operand and bit count.
        DATA TDISP          ; Displacement field.
        DATA TCWORK         ; Count and workspace register.
        DATA TWORKI         ; Workspace register and immediate.
        DATA TIMMED         ; Immediate only.
        DATA TWORK          ; Workspace register only.
        DATA TNONE          ; No operands.
*
* Handle instructions that take a source address and a register destination.
*
TDUALS  ANDI R8, >03FF      ; Destination is reg only, so AND off other bits.
*
* Handle instructions that take a source address and a destination address.
*
TDUALSD MOV R8, R1          ; Do we have 1 or 2 operand words?
        ANDI R1, >0030
        CI R1, >0020
        JEQ TDUAL2
        MOV R8, R1
        ANDI R1, >0C00
        CI R1, >0800
        JEQ TDUAL1
TDUAL0  BL @POPCODE         ; No operand words.
        JMP TDUAL3
TDUAL1  BL @POPCOD1         ; Single operand word.
        JMP TDUAL3
TDUAL2  MOV R8, R1
        ANDI R1, >0C00
        CI R1, >0800
        JNE TDUAL1
        BL @POPCOD2         ; Two operand words.
TDUAL3  MOV R8, R1          ; Print the source address.
        BL @PRSD
        LI R2, MCOMMA       ; Print a comma and a space.
        BL @STROUT
        MOV R8, R1          ; Print the destination address.
        SRL R1, 6
        BL @PRSD
        BL @DISEND
*
* Handle instructions that take a source address.
*
TSRC    MOV R8, R1          ; Do we have an operand word?
        ANDI R1, >0030
        CI R1, >0020
        JNE TSRC1
        BL @POPCOD1
        JMP TSRC2
TSRC1   BL @POPCODE
TSRC2   MOV R8, R1          ; Print the source address.
        BL @PRSD
        B @DISEND
*
* Handle instructions that take a source address and a bit count.
*
TCSRC   MOV R8, R1          ; Do we have an operand word?
        ANDI R1, >0030
        CI R1, >0020
        JNE TCSRC1
        BL @POPCOD1
        JMP TCSRC2
TCSRC1  BL @POPCODE
TCSRC2  MOV R8, R1          ; Print the source address.
        BL @PRSD
        LI R2, MCOMMA       ; Print a comma and a space.
        BL @STROUT
        MOV R8, R1          ; Extract the bit count field.
        SRL R1, 2
        JMP TCBIT           ; And go print it.
*
* Handle instructions that have a displacement relative to PC.
*
TDISP   BL @POPCODE         ; Print the opcode name.
        LI R1, >3E00        ; Print '>' before the hex address.
        BL @CHROUT
        MOV R8, R1          ; Get the displacement from the instruction word.
        ANDI R1, >00FF
        CI R1, >0080
        JL TDISP1
        ORI R1, >FF00       ; Make the displacement negative.
TDISP1  SLA R1, 1           ; Multiply the displacement by 2.
        A R4, R1            ; Add the current PC to the displacement.
        BL @PRHEX           ; Print the final addres.
        B @DISEND
*
* Handle instructions that have a workspace register and a bit count.
*
TCWORK  BL @POPCODE         ; Print the opcode name.
        MOV R8, R1
        ANDI R1, >000F
        BL @PREG            ; Print the register name.
        LI R2, MCOMMA       ; Print a comma and a space.
        BL @STROUT
        MOV R8, R1          ; Get the bit count.
        ANDI R1, >00F0      ; If it is zero, then use R0 as the bit count.
TCBIT   JEQ BITR0
        SRA R1, 4
        CLR R2
        BL @PRDEC           ; Print the literal bit count.
        B @DISEND
BITR0   LI R2, MBITR0
        BL @STROUT
        B @DISEND
MBITR0  TEXT 'R0'
        BYTE 0
*
* Handle instructions that have a workspace register and an immediate.
*
TWORKI  BL @POPCOD1         ; Print the immediate word and the opcode name.
        MOV R8, R1
        ANDI R1, >000F
        BL @PREG            ; Print the register name.
        LI R2, MCOMMA       ; Print a comma and a space.
        BL @STROUT
        JMP TIMMED1
*
* Handle instructions that have an immediate operand only.
*
TIMMED  BL @POPCOD1         ; Print the immediate word and the opcode name.
TIMMED1 LI R1, >3E00        ; Print '>' before the immediate value.
        BL @CHROUT
        MOV *R4+, R1        ; Print the immediate value.
        BL @PRHEX
        B @DISEND
*
* Handle instructions that have a workspace register operand only.
*
TWORK   BL @POPCODE         ; Print the opcode name.
        MOV R8, R1
        ANDI R1, >000F
        BL @PREG            ; Print the register name.
        B @DISEND
*
* Handle instructions that have no operands.
*
TNONE   BL @POPCODE
        B @DISEND
*
* Print two operand words in hexadecimal and then the opcode.
*
POPCOD2 DECT R10
        MOV R11, *R10
        MOV *R4, R1
        BL @PRHEX
        LI R2, MBLANK0
        BL @STROUT
        MOV @2(R4), R1
        BL @PRHEX
        LI R2, MBLANK0
        JMP POPCOD
*
* Print a single operand word in hexadecimal and then the opcode.
*
POPCOD1 DECT R10
        MOV R11, *R10
        MOV *R4, R1
        BL @PRHEX
        LI R2, MBLANK
        JMP POPCOD
*
* Print the opcode for the current instruction followed by a space.
* On entry, R2 should point to MBLANK, MBLANK2, or MBLANK0 to space
* over to the opcode column in the display.
*
POPCODE LI R2, MBLANK2
        DECT R10
        MOV R11, *R10
POPCOD  BL @STROUT
        MOVB @4(R7), R1
        BL @CHROUT
        MOVB @5(R7), R1
        BL @CHROUT
        MOVB @6(R7), R1
        BL @CHROUT
        MOVB @7(R7), R1
        BL @CHROUT
        LI R1, >2000
        MOV *R10+, R11
        B @CHROUT
*
* Print the register number in R1.
*
PREG    DECT R10
        MOV R11, *R10
        DECT R10
        MOV R1, *R10
        LI R1, >5200        ; Print 'R'
        BL @CHROUT
        MOV *R10+, R1
        CLR R2
        BL @PRDEC           ; Print register number in decimal.
        MOV *R10+, R11
        B *R11
*
* Print a source or destination address based on the low 6 bits in R1.
*
PRSD    DECT R10            ; Save R11 and R1 on the stack.
        MOV R11, *R10
        DECT R10
        MOV R1, *R10
        ANDI R1, >0030      ; Inspect the addressing mode bits.
        JEQ PRSD0
        CI R1, >0020
        JL PRSD1
        JH PRSD3
PRSD2   LI R1, >4000        ; Symbolic label.
        BL @CHROUT
        LI R1, >3E00
        BL @CHROUT
        MOV *R4+, R1
        BL @PRHEX
        MOV *R10, R1        ; Label followed by register number if not R0.
        ANDI R1, >000F
        JEQ PRSDEND
        LI R1, >2800
        BL @CHROUT
        MOV *R10, R1
        ANDI R1, >000F
        BL @PREG
        LI R1, >2900
        BL @CHROUT
        JMP PRSDEND
PRSD3   LI R1, >2A00        ; Register indirect with auto-increment.
        BL @CHROUT
        MOV *R10, R1        ; Register number only.
        ANDI R1, >000F
        BL @PREG
        LI R1, >2B00
        BL @CHROUT
        JMP PRSDEND
PRSD1   LI R1, >2A00        ; Register indirect.
        BL @CHROUT
PRSD0   MOV *R10, R1        ; Register number only.
        ANDI R1, >000F
        BL @PREG
PRSDEND INCT R10            ; Pop the stack frame and return.
        MOV *R10+, R11
        B *R11
*
********************************************************************************
*                     Utility routines for the monitor
********************************************************************************
*
* Skip whitespace in the line buffer and return the next character.
* The next character is returned in R0 and this subroutine skips past it.
*
SKIPWS  MOVB *R7+, R0
        ANDI R0, >FF00
        CI R0, >2000
        JEQ SKIPWS
        BL *R11
*
* Gets the next hexadecimal word from the input line at R7.
* R2 is the value on exit.  R3 is set to 0 if the value is OK,
* or to FFFF if there is no hexadecimal number on the line.
*
GETHEX  CLR R2              ; Reset the output value to zero.
        SETO R3             ; R3 is FFFF if no hex digits seen.
HEXWS   MOVB *R7+, R0       ; Skip whitespace if present.
        ANDI R0, >FF00
        CI R0, >2000
        JEQ HEXWS
        DEC R7
HEXLP   MOVB *R7, R0        ; Get the next character.
        ANDI R0, >FF00
        CI R0, >3000        ; Do we have a hexadecimal digit?
        JL HEXEND
        CI R0, >3A00
        JL HEXGOT
        CI R0, >4100
        JL HEXEND
        CI R0, >4700
        JHE HEXEND
        AI R0, >F900        ; Subtract 7 to convert A-F into 10-15.
HEXGOT  ANDI R0, >0F00      ; Extract the digit.
        SWPB R0
        SLA R2, 4           ; Shift the digit into R2.
        A R0, R2
        CLR R3              ; Clear R3 to indicate that we got a digit.
        INC R7              ; Move onto the next character in the line.
        JMP HEXLP
HEXEND  B *R11
*
* Allow the user to pause or break the current long-running command.
*
PAUSE   DECT R10            ; Save R11 on the stack.
        MOV R11, *R10
        LI R2, 0            ; Check for a character but don't wait.
        BL @CHRIN
        CI R1, >FFFF        ; Nothing to do if no character seen.
        JEQ PAUSEND
        CI R1, >0300        ; Did the user press CTRL-C?
        JEQ PBREAK
        LI R2, >FFFF        ; Output is paused, wait for another character.
        BL @CHRIN
        CI R1, >0300        ; Stop again if the user pressed CTRL-C.
        JEQ PBREAK
PAUSEND MOV *R10+, R11      ; Return to the caller.
        B *R11
PBREAK  BL @CTRLC           ; Print "^C" on the terminal.
        MOV *R10+, R11      ; Pop R11 from the stack.
        B @START            ; Go back to the main monitor loop.
*
********************************************************************************
*                                  Help text
********************************************************************************
*
HELP    TEXT 'Mnnnn       Show/modify memory starting at nnnn'
        BYTE >0D, >0A
        TEXT 'Dnnnn,mmmm  Display memory between nnnn and mmmm'
        BYTE >0D, >0A
        TEXT 'Dnnnn       Display 256 bytes of memory starting at nnnn'
        BYTE >0D, >0A
        TEXT 'D           Display the next 256 bytes of memory'
        BYTE >0D, >0A
        TEXT 'Gnnnn       Go execute the code starting at nnnn'
        BYTE >0D, >0A
        TEXT 'Lnnnn       Disassemble instructions starting at nnnn (list)'
        BYTE >0D, >0A
        TEXT 'Lnnnn,mmmm  Disassemble instructions between nnnn and mmmm'
        BYTE >0D, >0A
        TEXT 'B           Boot the code in the cartridge'
        BYTE >0D, >0A
        TEXT 'R           Generate a random number'
        BYTE >0D, >0A
        BYTE >00
*
********************************************************************************
*                     Opcode table for the disassembler
********************************************************************************
*
        COPY 'ueopcod.asm'
*
********************************************************************************
*                       Pad to the end of the 4K ROM
********************************************************************************
*
        RORG >1000
        END
