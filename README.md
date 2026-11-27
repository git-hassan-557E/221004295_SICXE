ECE3502 - SIC/XE Two-Pass Assembler

A command-line two-pass SIC/XE assembler written in C++17. It reads a SIC/XE .asm source file, assigns addresses, resolves symbols/literals/expressions, encodes Formats 1-4, and writes caret-separated (^) H, T, M, and E object records.

Environment \& Build

Language \& Standard: C++ (C++17)
Compiler: MinGW-W64 g++ 16.2.0 (i686-ucrt-posix-dwarf)
Target \& Runtime: Windows (x86/x64); statically linked (-static), no external runtime or companion DLLs required
Runnable File: src/m.exe



How Both Passes Work

Pass 1 (src/parser.h, src/pass1.h, src/tables.h): Parses source lines (comments, labels, +, opcodes, operands, quoted constants), assigns LOCCTR using OPTAB (59 opcodes) and directives, builds SYMTAB, deduplicates and pools literals in LITTAB (LTORG/END), and computes program length.
Pass 2 (src/pass2.h, src/objwriter.h): Resolves forward references and arithmetic expressions, encodes Formats 1-4 (simple, #, @, ,X, PC-relative, BASE-relative, direct, extended) and BYTE/WORD, reports line-level errors, and outputs H/T/M/E records.

