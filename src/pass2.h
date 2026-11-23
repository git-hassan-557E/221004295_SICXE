#ifndef PASS2_H
#define PASS2_H

#include <iostream>
#include <iomanip>
#include "tables.h"
#include "parser.h"
using namespace std;

bool encodeFormat1(const ParsedLine& pl, const OpcodeInfo& info, string& outObj, string& err) {
    if (!pl.operand.empty()) {
        err = "Format 1 instruction '" + pl.opcode + "' takes no operand";
        return false;
    }
    outObj = toHex(info.opcode, 2);
    return true;
}

bool encodeFormat2(const ParsedLine& pl, const OpcodeInfo& info, string& outObj, string& err) {
    int r1 = 0, r2 = 0;
    if (info.form == OperandForm::R) {
        if (pl.operand.empty()) {
            err = "Missing register operand for '" + pl.opcode + "'";
            return false;
        }
        auto it = REGTAB.find(toUpperStr(pl.operand));
        if (it == REGTAB.end()) {
            err = "Invalid register '" + pl.operand + "' for '" + pl.opcode + "'";
            return false;
        }
        r1 = it->second;
    } else if (info.form == OperandForm::R_R || info.form == OperandForm::R_N) {
        size_t comma = pl.operand.find(',');
        if (comma == string::npos || pl.operand.find(',', comma + 1) != string::npos) {
            err = "Invalid operand form for '" + pl.opcode + "'";
            return false;
        }
        string p1 = pl.operand.substr(0, comma);
        string p2 = pl.operand.substr(comma + 1);
        auto it1 = REGTAB.find(toUpperStr(p1));
        if (it1 == REGTAB.end()) {
            err = "Invalid register '" + p1 + "' for '" + pl.opcode + "'";
            return false;
        }
        r1 = it1->second;
        if (info.form == OperandForm::R_R) {
            auto it2 = REGTAB.find(toUpperStr(p2));
            if (it2 == REGTAB.end()) {
                err = "Invalid register '" + p2 + "' for '" + pl.opcode + "'";
                return false;
            }
            r2 = it2->second;
        } else {
            int n = 0;
            if (!parseNonNegDec(p2, n) || n < 1 || n > 16) {
                err = "Invalid shift count '" + p2 + "' (expected 1..16)";
                return false;
            }
            r2 = n - 1;
        }
    } else if (info.form == OperandForm::N) {
        int n = 0;
        if (!parseNonNegDec(pl.operand, n) || n < 0 || n > 15) {
            err = "Invalid SVC number '" + pl.operand + "' (expected 0..15)";
            return false;
        }
        r1 = n;
    } else {
        err = "Unsupported Format 2 form for '" + pl.opcode + "'";
        return false;
    }

    outObj = toHex(info.opcode, 2) + toHex(r1, 1) + toHex(r2, 1);
    return true;
}

bool runPass2(AssemblerState& state) {
    bool pass2ErrorFound = false;
    for (ParsedLine& pl : state.parsedProgram) {
        if (pl.isCommentOrBlank) continue;
        auto opIt = OPTAB.find(pl.opcode);
        if (opIt == OPTAB.end()) continue;

        if (opIt->second.format == 1) {
            if (!encodeFormat1(pl, opIt->second, pl.objectCode, pl.errorMsg)) {
                pass2ErrorFound = true;
            }
        } else if (opIt->second.format == 2) {
            if (!encodeFormat2(pl, opIt->second, pl.objectCode, pl.errorMsg)) {
                pass2ErrorFound = true;
            }
        }
    }

    cout << "--- Pass 2: Format 1 & 2 Encoding ---\n";
    cout << left << setw(5)  << "Line"
         << setw(8)  << "LOCCTR"
         << setw(10) << "Opcode"
         << setw(14) << "Operand"
         << setw(10) << "ObjCode"
         << "Status\n";
    cout << "------------------------------------------------------------\n";
    for (const ParsedLine& pl : state.parsedProgram) {
        if (pl.isCommentOrBlank) continue;
        auto opIt = OPTAB.find(pl.opcode);
        if (opIt == OPTAB.end() || (opIt->second.format != 1 && opIt->second.format != 2)) continue;

        cout << left << setw(5) << pl.lineNumber
             << right << uppercase << hex << setw(6) << setfill('0') << pl.address
             << dec << setfill(' ') << "  "
             << left << setw(10) << pl.opcode
             << setw(14) << (pl.operand.empty() ? "-" : pl.operand)
             << setw(10) << (pl.objectCode.empty() ? "-" : pl.objectCode)
             << (pl.errorMsg.empty() ? "OK" : ("ERROR: " + pl.errorMsg)) << "\n";
    }
    cout << "------------------------------------------------------------\n\n";

    if (pass2ErrorFound) {
        cerr << "Pass 2 failed due to errors above.\n";
        return false;
    }

    return true;
}

#endif
