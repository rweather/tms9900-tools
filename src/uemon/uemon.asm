        TITL 'UEMON'
********************************************************************************
*     Machine monitor for the Usagi Electric TMS9900 Homebrew Mini Computer
********************************************************************************
*
* Copy in the BIOS code to provide the hardware facilities.
*
        COPY 'uebios.asm'
*

START   XOP R11, 0
        JMP START
*
********************************************************************************
*                       Pad to the end of the 4K ROM
********************************************************************************
*
        RORG >1000
        END
