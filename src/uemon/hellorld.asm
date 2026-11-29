        TITL 'HELLORLD'
        RORG >1300
STROUT  EQU >0084           ; Address of STROUT routine in the BIOS.
ENDTASK EQU >0094           ; Address of ENDTASK routine in the BIOS.
EXAMPLE LI R2, STRING       ; Load the address of STRING into R2.
        BL @STROUT          ; Call the STROUT routine in the BIOS.
        B @ENDTASK          ; Return to the machine monitor.
STRING  TEXT 'Hellorld!'    ; The most important message in the world!
        BYTE >0D, >0A, 0    ; CRLF and NUL terminator.
        END
