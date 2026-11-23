. Developmental Test 2: Pass 1 LITTAB, Literal Deduplication, and LTORG / END Pools
LITTEST START   0
FIRST   LDA     =C'EOF'
        LDX     =X'05'
        STA     BUFFER
. Duplicate literal =C'EOF' must reuse the existing LITTAB entry
        LDA     =C'EOF'
        LTORG
BUFFER  RESW    1
. New literals after LTORG must be allocated at END
        LDA     =C'OK'
        LDCH    =X'F1A2'
        RSUB
        END     FIRST
