#ifndef PASS1_H
#define PASS1_H

#include <iostream>
#include <iomanip>
#include "tables.h"
#include "parser.h"
using namespace std;

bool runPass1(AssemblerState& state, bool initialErrorFound) {
    bool pass1ErrorFound = initialErrorFound;
    int locctr = 0;
    bool seenFirstStmt = false;
    bool seenEnd = false;

    // Allocate pending literals at LTORG or END
    auto allocateLiteralPool = [&](ParsedLine& poolLine) {
        for (const string& litKey : state.litOrder) {
            LiteralEntry& lit = state.LITTAB[litKey];
            if (lit.address == -1) {
                lit.address = locctr;
                poolLine.allocatedLiterals.push_back(litKey);
                locctr += lit.byteSize;
                if (locctr > 0x100000) {
                    poolLine.errorMsg = "Address overflow beyond FFFFF in literal pool";
                    pass1ErrorFound = true;
                }
            }
        }
    };

    for (ParsedLine& pl : state.parsedProgram) {
        if (pl.isCommentOrBlank) continue;

        if (seenEnd) {
            pl.errorMsg = "Statement found after END directive";
            pass1ErrorFound = true;
            continue;
        }

        if (!seenFirstStmt && pl.opcode == "START") {
            seenFirstStmt = true;
            state.progName = pl.label;
            if (!pl.label.empty() && (!isValidSymbolName(pl.label) || pl.label.size() > 6)) {
                pl.errorMsg = "Invalid START program name '" + pl.label + "' (max 6 chars)";
                pass1ErrorFound = true;
            } else if (!pl.operand.empty()) {
                if (!parseHexValue(pl.operand, state.startAddr)) {
                    pl.errorMsg = "Invalid hexadecimal START address '" + pl.operand + "'";
                    pass1ErrorFound = true;
                }
            }
            locctr = state.startAddr;
            pl.address = locctr;
            continue;
        }
        seenFirstStmt = true;
        pl.address = locctr;

        if (!pl.label.empty()) {
            if (!isValidSymbolName(pl.label)) {
                pl.errorMsg = "Invalid symbol name '" + pl.label + "'";
                pass1ErrorFound = true;
            } else if (state.SYMTAB.find(pl.label) != state.SYMTAB.end()) {
                pl.errorMsg = "Duplicate symbol '" + pl.label + "'";
                pass1ErrorFound = true;
            } else {
                state.SYMTAB[pl.label] = locctr;
                state.symOrder.push_back(pl.label);
            }
        }

        if (!pl.errorMsg.empty()) continue;

        //calc size
        auto opIt = OPTAB.find(pl.opcode);
        if (opIt != OPTAB.end()) {
            if (opIt->second.format == 1) pl.byteSize = 1;
            else if (opIt->second.format == 2) pl.byteSize = 2;
            else pl.byteSize = pl.isExtended ? 4 : 3;

            if (!pl.operand.empty() && pl.operand[0] == '=') {
                if (opIt->second.form != OperandForm::M) {
                    pl.errorMsg = "Literal operand not allowed for '" + pl.opcode + "'";
                    pass1ErrorFound = true;
                } else {
                    string litToken = pl.operand;
                    bool inQuotes = false;
                    for (size_t k = 0; k < litToken.size(); ++k) {
                        if (litToken[k] == '\'') inQuotes = !inQuotes;
                        else if (litToken[k] == ',' && !inQuotes) {
                            if (toUpperStr(litToken.substr(k + 1)) == "X") {
                                litToken = litToken.substr(0, k);
                            }
                            break;
                        }
                    }
                    string litHex;
                    int litSize = 0;
                    if (!parseByteConstant(litToken.substr(1), litHex, litSize, pl.errorMsg)) {
                        pass1ErrorFound = true;
                    } else if (state.LITTAB.find(litHex) == state.LITTAB.end()) {
                        state.LITTAB[litHex] = {litToken, litHex, litSize, -1};
                        state.litOrder.push_back(litHex);
                    }
                }
            }
        } else if (pl.opcode == "WORD") {
            if (pl.operand.empty()) {
                pl.errorMsg = "Missing operand for WORD";
            } else {
                pl.byteSize = 3;
            }
        } else if (pl.opcode == "RESW") {
            int count = 0;
            if (!parsePositiveDec(pl.operand, count)) {
                pl.errorMsg = "Invalid RESW count '" + pl.operand + "'";
            } else {
                pl.byteSize = 3 * count;
            }
        } else if (pl.opcode == "RESB") {
            int count = 0;
            if (!parsePositiveDec(pl.operand, count)) {
                pl.errorMsg = "Invalid RESB count '" + pl.operand + "'";
            } else {
                pl.byteSize = count;
            }
        } else if (pl.opcode == "BYTE") {
            pl.byteSize = calcByteConstSize(pl.operand, pl.errorMsg);
        } else if (pl.opcode == "BASE") {
            if (pl.operand.empty()) {
                pl.errorMsg = "Missing operand for BASE";
            }
            pl.byteSize = 0;
        } else if (pl.opcode == "NOBASE") {
            if (!pl.operand.empty()) {
                pl.errorMsg = "NOBASE does not take an operand";
            }
            pl.byteSize = 0;
        } else if (pl.opcode == "LTORG") {
            if (!pl.operand.empty()) {
                pl.errorMsg = "LTORG does not take an operand";
            } else {
                allocateLiteralPool(pl);
            }
            pl.byteSize = 0;
        } else if (pl.opcode == "END") {
            pl.byteSize = 0;
            seenEnd = true;
            allocateLiteralPool(pl);
        } else if (pl.opcode == "START") {
            pl.errorMsg = "Duplicate or misplaced START directive";
        } else {
            pl.errorMsg = "Invalid operation/mnemonic '" + pl.opcode + "'";
        }

        if (!pl.errorMsg.empty()) {
            pass1ErrorFound = true;
            continue;
        }

        locctr += pl.byteSize;
        if (locctr > 0x100000) {
            pl.errorMsg = "Address overflow beyond FFFFF";
            pass1ErrorFound = true;
        }
    }

    state.programLength = locctr - state.startAddr;

    cout << "--- Pass 1: LOCCTR & Parsed Source (" << state.parsedProgram.size() << " lines) ---\n";
    cout << left << setw(5)  << "Line"
         << setw(8)  << "LOCCTR"
         << setw(10) << "Label"
         << setw(4)  << "Ext"
         << setw(10) << "Opcode"
         << setw(18) << "Operand"
         << "Status\n";
    cout << "--------------------------------------------------------------------\n";

    for (const ParsedLine& pl : state.parsedProgram) {
        if (pl.isCommentOrBlank) {
            cout << left << setw(5) << pl.lineNumber
                 << setw(50) << "[Comment / Blank Line]"
                 << "SKIP\n";
            continue;
        }
        cout << left << setw(5) << pl.lineNumber;
        if (pl.address >= 0) {
            cout << right << uppercase << hex << setw(6) << setfill('0') << pl.address
                 << dec << setfill(' ') << "  ";
        } else {
            cout << left << setw(8) << "-";
        }
        cout << left << setw(10) << (pl.label.empty() ? "-" : pl.label)
             << setw(4)  << (pl.isExtended ? "+" : "-")
             << setw(10) << pl.opcode
             << setw(18) << (pl.operand.empty() ? "-" : pl.operand)
             << (pl.errorMsg.empty() ? "OK" : ("ERROR: " + pl.errorMsg)) << "\n";

        for (const string& litKey : pl.allocatedLiterals) {
            const LiteralEntry& lit = state.LITTAB[litKey];
            cout << left << setw(5) << "  *"
                 << right << uppercase << hex << setw(6) << setfill('0') << lit.address
                 << dec << setfill(' ') << "  "
                 << left << setw(10) << "*"
                 << setw(4)  << "-"
                 << setw(10) << lit.name
                 << setw(18) << ("(Hex: " + lit.hexValue + ")")
                 << "POOL\n";
        }
    }
    cout << "--------------------------------------------------------------------\n\n";

    cout << "--- Pass 1: Symbol Table (SYMTAB) ---\n";
    cout << left << setw(12) << "Symbol" << "Address\n";
    cout << "------------------------\n";
    for (const string& sym : state.symOrder) {
        cout << left << setw(12) << sym
             << right << uppercase << hex << setw(6) << setfill('0') << state.SYMTAB[sym]
             << dec << setfill(' ') << "\n";
    }
    cout << "------------------------\n\n";

    if (!state.litOrder.empty()) {
        cout << "--- Pass 1: Literal Table (LITTAB) ---\n";
        cout << left << setw(14) << "Literal"
             << setw(14) << "Hex Value"
             << setw(6)  << "Size"
             << "Address\n";
        cout << "------------------------------------------\n";
        for (const string& litKey : state.litOrder) {
            const LiteralEntry& lit = state.LITTAB[litKey];
            cout << left << setw(14) << lit.name
                 << setw(14) << lit.hexValue
                 << setw(6)  << lit.byteSize
                 << right << uppercase << hex << setw(6) << setfill('0') << lit.address
                 << dec << setfill(' ') << "\n";
        }
        cout << "------------------------------------------\n\n";
    }

    cout << "Program Name  : " << (state.progName.empty() ? "(none)" : state.progName) << "\n";
    cout << "Start Address : " << right << uppercase << hex << setw(6) << setfill('0') << state.startAddr << "\n";
    cout << "Program Length: " << right << uppercase << hex << setw(6) << setfill('0') << state.programLength
         << dec << setfill(' ') << "\n\n";

    if (!seenEnd) {
        cerr << "Missing END directive.\n";
        pass1ErrorFound = true;
    }
    if (pass1ErrorFound) {
        cerr << "Pass 1 failed due to errors above.\n";
        return false;
    }

    return true;
}

#endif
