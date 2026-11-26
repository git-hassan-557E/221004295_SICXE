#ifndef TABLES_H
#define TABLES_H

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
using namespace std;


const unordered_set<string> DIRECTIVES = {
    "START", "END", "BYTE", "WORD", "RESB", "RESW", "BASE", "NOBASE", "LTORG"
};

struct LiteralEntry {
    string name;
    string hexValue;
    int byteSize = 0;
    int address = -1;
};

struct ParsedLine {
    int lineNumber = 0;
    string rawLine;
    bool isCommentOrBlank = false;
    int address = -1;
    int byteSize = 0;
    string label;
    bool isExtended = false; 
    string opcode;           
    string operand;          
    string errorMsg;        
    string objectCode;
    int modHalfBytes = 0;
    vector<string> allocatedLiterals;
};

struct AssemblerState {
    string progName;
    int startAddr = 0;
    int programLength = 0;
    int entryAddr = -1;
    vector<ParsedLine> parsedProgram;
    unordered_map<string, int> SYMTAB;
    vector<string> symOrder;
    unordered_map<string, LiteralEntry> LITTAB;
    vector<string> litOrder;
};

enum class OperandForm {
    NONE, 
    R,    
    R_R,  
    R_N,  
    N,    
    M     
};

struct OpcodeInfo {
    int opcode;      
    int format;       
    OperandForm form; 
};


const unordered_map<string, OpcodeInfo> OPTAB = {
    
    {"FIX",    {0xC4, 1, OperandForm::NONE}},
    {"FLOAT",  {0xC0, 1, OperandForm::NONE}},
    {"HIO",    {0xF4, 1, OperandForm::NONE}},
    {"NORM",   {0xC8, 1, OperandForm::NONE}},
    {"SIO",    {0xF0, 1, OperandForm::NONE}},
    {"TIO",    {0xF8, 1, OperandForm::NONE}},

    
    {"CLEAR",  {0xB4, 2, OperandForm::R}},
    {"TIXR",   {0xB8, 2, OperandForm::R}},

    
    {"ADDR",   {0x90, 2, OperandForm::R_R}},
    {"COMPR",  {0xA0, 2, OperandForm::R_R}},
    {"DIVR",   {0x9C, 2, OperandForm::R_R}},
    {"MULR",   {0x98, 2, OperandForm::R_R}},
    {"RMO",    {0xAC, 2, OperandForm::R_R}},
    {"SUBR",   {0x94, 2, OperandForm::R_R}},

    
    {"SHIFTL", {0xA4, 2, OperandForm::R_N}},
    {"SHIFTR", {0xA8, 2, OperandForm::R_N}},

    
    {"SVC",    {0xB0, 2, OperandForm::N}},

    
    {"ADD",    {0x18, 3, OperandForm::M}},
    {"ADDF",   {0x58, 3, OperandForm::M}},
    {"AND",    {0x40, 3, OperandForm::M}},
    {"COMP",   {0x28, 3, OperandForm::M}},
    {"COMPF",  {0x88, 3, OperandForm::M}},
    {"DIV",    {0x24, 3, OperandForm::M}},
    {"DIVF",   {0x64, 3, OperandForm::M}},
    {"J",      {0x3C, 3, OperandForm::M}},
    {"JEQ",    {0x30, 3, OperandForm::M}},
    {"JGT",    {0x34, 3, OperandForm::M}},
    {"JLT",    {0x38, 3, OperandForm::M}},
    {"JSUB",   {0x48, 3, OperandForm::M}},
    {"LDA",    {0x00, 3, OperandForm::M}},
    {"LDB",    {0x68, 3, OperandForm::M}},
    {"LDCH",   {0x50, 3, OperandForm::M}},
    {"LDF",    {0x70, 3, OperandForm::M}},
    {"LDL",    {0x08, 3, OperandForm::M}},
    {"LDS",    {0x6C, 3, OperandForm::M}},
    {"LDT",    {0x74, 3, OperandForm::M}},
    {"LDX",    {0x04, 3, OperandForm::M}},
    {"LPS",    {0xD0, 3, OperandForm::M}},
    {"MUL",    {0x20, 3, OperandForm::M}},
    {"MULF",   {0x60, 3, OperandForm::M}},
    {"OR",     {0x44, 3, OperandForm::M}},
    {"RD",     {0xD8, 3, OperandForm::M}},
    {"SSK",    {0xEC, 3, OperandForm::M}},
    {"STA",    {0x0C, 3, OperandForm::M}},
    {"STB",    {0x78, 3, OperandForm::M}},
    {"STCH",   {0x54, 3, OperandForm::M}},
    {"STF",    {0x80, 3, OperandForm::M}},
    {"STI",    {0xD4, 3, OperandForm::M}},
    {"STL",    {0x14, 3, OperandForm::M}},
    {"STS",    {0x7C, 3, OperandForm::M}},
    {"STSW",   {0xE8, 3, OperandForm::M}},
    {"STT",    {0x84, 3, OperandForm::M}},
    {"STX",    {0x10, 3, OperandForm::M}},
    {"SUB",    {0x1C, 3, OperandForm::M}},
    {"SUBF",   {0x5C, 3, OperandForm::M}},
    {"TD",     {0xE0, 3, OperandForm::M}},
    {"TIX",    {0x2C, 3, OperandForm::M}},
    {"WD",     {0xDC, 3, OperandForm::M}},

    
    {"RSUB",   {0x4C, 3, OperandForm::NONE}}
};


const unordered_map<string, int> REGTAB = {
    {"A", 0}, {"X", 1}, {"L", 2}, {"B", 3}, {"S", 4},
    {"T", 5}, {"F", 6}, {"PC", 8}, {"SW", 9}
};

#endif
