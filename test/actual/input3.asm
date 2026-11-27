. Test 3: Remaining Formats, Directives, Non-Zero START, and Exact Boundaries
. Covers: Format 1 (NORM, FIX), Format 2 (SHIFTL/SHIFTR 1 & 16, SVC 0 & 15, ADDR, RMO),
.         Direct abs (#0, #4095), PC-rel (+2047 max, +2048 -> BASE fallback, -2048 min),
.         Base-rel (0 min, 4095 max), NOBASE, +RSUB, WORD (-1, abs expr, reloc M(06)),
.         exact 30-byte (1E) T-record split, non-zero START M-offsets, and default END.
BOUND   START   1000
STARTX  NORM
        FIX
        SHIFTL  A,1
        SHIFTR  S,16
        SVC     0
        SVC     15
        ADDR    S,A
        RMO     A,X
        LDA     #4095
        LDX     #0
        +LDB    #BREF
        BASE    BREF
        LDA     PCMAX
        LDA     BREF
BACKPT  LDA     BMAX
        NOBASE
        +STA    BMAX
        +RSUB
NEGVAL  WORD    -1
SPAN    WORD    BMAX - BREF + 1
RELPTR  WORD    BREF
PAD1    RESB    2024
PCMAX   BYTE    X'7F'
PCMIN   LDA     BACKPT
BREF    BYTE    X'00'
PAD2    RESB    4094
BMAX    BYTE    X'FF'
        END
