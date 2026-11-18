ECE3502 — SIC/XE Two-Pass Assembler: a command-line two-pass assembler for the **SIC/XE** architecture, implemented in C++.



1. Environment & Build Instructions

- Language & Standard: C++
- Compiler: MinGW-W64 g++ 16.2.0 
- Target Architecture: Windows x86/x64 
Runnable File: src/assembler.exe



2. Rebuild the Executable
From the root of the repository, run:
g++ -std=c++17 -Wall -Wextra -static src/main.cpp -o src/assembler.exe



3. Running the Assembler (CLI)
Pass the input .asm file (and optionally the desired output `.obj` file path)
.\src\assembler.exe test/dev0_sample.asm


Or specify both the input .asm and output .obj paths explicitly:
.\src\assembler.exe test/actual/input1.asm test/actual/output1.obj


