DEMO    START   0
ENTRY   NORM
        COMPR   A,B
        LDA     #5
        STA     VALUE
        +JSUB   TARGET
VALUE   RESW    1
TARGET  RSUB
        END     ENTRY
