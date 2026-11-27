. Developmental Test 4: Format 3 & 4 Addressing (PC-relative, Base-relative, #, @, ,X, +)
ADRTST  START   0
FIRST   LDA     #10
        +LDB    #FARVAL
        BASE    FARVAL
        LDA     FARVAL
        ADD     FARVAL+3
LOOP    LDX     #0
        LDCH    TABLE,X
        STA     RESULT
        LDA     =C'OK'
        +LDA    #4096
        +JSUB   HELPER
        J       LOOP
        NOBASE
        J       @RETADDR
        LTORG
RESULT  RESW    1
TABLE   BYTE    C'ABCD'
RETADDR WORD    DONE
GAP     RESB    3000
FARVAL  WORD    77
FAR2    WORD    88
HELPER  RSUB
DONE    +RSUB
        END     FIRST
