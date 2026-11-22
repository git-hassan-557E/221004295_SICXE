. Developmental Test 1: Source Line Parser
. Tests comments, blank lines, Formats 1-4, #, @, ,X, literals, and quoted spaces

PARSE1  START   0

. Format 1 and Format 2 (including space after comma)
ENTRY   NORM
        COMPR   A, B
        SHIFTL  A, 4
        CLEAR   X

. Format 3 & 4 addressing forms (#, @, ,X, +, literals)
        LDA     #5
        STA     @PTR
        LDCH    BUFFER, X
        +JSUB   TARGET
        LDA     =C'EOF '
        LDX     =X'05'

. Directives and quoted constants with spaces
        BASE    TARGET
        LTORG
MSG     BYTE    C'HELLO, SIC/XE!'
HEXVAL  BYTE    X'F1'
ONE     WORD    1
LEN     WORD    TARGET - ENTRY
PTR     RESW    1
BUFFER  RESB    64
        NOBASE
TARGET  RSUB
        END     ENTRY
