SUMCHK  START   0
MAIN    FIX
        CLEAR   X
        LDA     #12
        ADD     NUM1
        STA     RESULT
        +JSUB   FINISH
NUM1    WORD    25
RESULT  RESW    1
FINISH  RSUB
        END     MAIN
