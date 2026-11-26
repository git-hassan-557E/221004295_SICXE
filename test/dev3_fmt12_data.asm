. Developmental Test 3: Format 1/2, BYTE/WORD Expressions, and Literals
DATATST START   0
STARTPT FIX
        NORM
        CLEAR   X
        COMPR   A,B
        TIXR    T
        SHIFTL  A,4
        SHIFTR  S,16
        SVC     3
        LDA     =C'OK'
        LTORG
MSG     BYTE    C'SIC/XE'
HEXDAT  BYTE    X'0F1A'
VALPOS  WORD    25
VALNEG  WORD    -1
EXPRABS WORD    2+3*4
LENDIFF WORD    FINISH - STARTPT
RELPTR  WORD    FINISH
RELOFF  WORD    FINISH + 3
        LDX     =X'FF'
FINISH  RSUB
        END     STARTPT
