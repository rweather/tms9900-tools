        TITL 'UEMON'
********************************************************************************
*     Machine monitor for the Usagi Electric TMS9900 Homebrew Mini Computer
********************************************************************************
*
* Copy in the BIOS code to provide the hardware facilities.
*
        COPY 'uebios.asm'
*

START   LI R1, >5C00    ; Prompt is a backslash.
        BL @GETLNU
        CI R1, 0        ; R1 = 0 on a BREAK
        JEQ START
        MOV R1, R2
        BL @STROUT
        LI R1, >0D00
        BL @CHROUT
        LI R1, >0A00
        BL @CHROUT
        JMP START

JSTART   XOP R11, 0
        BL @TASKID
        LI R2, MSG
        CI R1, 0
        JEQ PRMSG
        LI R2, OTHMSG
PRMSG   BL @STROUT
        LI R1, 63
        BL @DELAY
        JMP START
MSG     TEXT 'Hellorld!'
        BYTE 13, 10, 0
OTHMSG  TEXT 'Usagi!!!!'
        BYTE 13, 10, 0
*
BRKPT   RTWP
*
********************************************************************************
*                       Pad to the end of the 4K ROM
********************************************************************************
*
        RORG >1000
        END
