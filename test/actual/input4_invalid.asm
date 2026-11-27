. Test 4: Invalid Expressions (Beck Sec. 2.3.3 p. 77) & Invalid Pass 2 Operands
. Pass 1 succeeds so Pass 2 catches every invalid expression, undefined symbol,
. exact +2048 PC overflow without BASE, invalid addressing, and invalid Format 2 operand.
ERRTST  START   0
FIRST   LDA     UNDEF
        LDA     FARSYM
        LDA     #BUFFER,X
        SHIFTL  A,17
        CLEAR   Z
BAD1    WORD    BUFEND + BUFFER
BAD2    WORD    100 - BUFFER
BAD3    WORD    3 * BUFFER
BAD4    WORD    10 / 0
BUFFER  RESB    2026
BUFEND  RESW    1
FARSYM  WORD    1
        END     FIRST
