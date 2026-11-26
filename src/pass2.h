#ifndef PASS2_H
#define PASS2_H

#include <iostream>
#include <iomanip>
#include <cctype>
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

bool parseExprAtom(const string& expr, size_t& pos, const unordered_map<string, int>& SYMTAB,
                   long long& val, int& rel, string& err) {
    if (pos >= expr.size()) {
        err = "Malformed expression '" + expr + "'";
        return false;
    }
    if (isdigit(static_cast<unsigned char>(expr[pos]))) {
        long long num = 0;
        while (pos < expr.size() && isdigit(static_cast<unsigned char>(expr[pos]))) {
            if (num > 900000000000000000LL) {
                err = "Integer overflow in expression '" + expr + "'";
                return false;
            }
            num = num * 10 + (expr[pos] - '0');
            ++pos;
        }
        if (pos < expr.size() && (isalpha(static_cast<unsigned char>(expr[pos])) || expr[pos] == '_')) {
            err = "Malformed expression '" + expr + "'";
            return false;
        }
        val = num;
        rel = 0;
        return true;
    }
    if (isalpha(static_cast<unsigned char>(expr[pos]))) {
        size_t start = pos;
        while (pos < expr.size() && (isalnum(static_cast<unsigned char>(expr[pos])) || expr[pos] == '_')) {
            ++pos;
        }
        string sym = expr.substr(start, pos - start);
        auto it = SYMTAB.find(sym);
        if (it == SYMTAB.end()) {
            err = "Undefined symbol '" + sym + "'";
            return false;
        }
        val = it->second;
        rel = 1;
        return true;
    }
    err = "Malformed expression '" + expr + "'";
    return false;
}


bool evaluateExpression(const string& expr, const unordered_map<string, int>& SYMTAB,
                        long long& outVal, bool& outIsRelative, string& err) {
    if (expr.empty()) {
        err = "Empty expression";
        return false;
    }
    size_t pos = 0;
    int leadingSign = 1;
    if (expr[pos] == '+' || expr[pos] == '-') {
        leadingSign = (expr[pos] == '-') ? -1 : 1;
        ++pos;
    }

    long long totalVal = 0;
    int totalRel = 0;
    long long termVal = 0;
    int termRel = 0;

    if (!parseExprAtom(expr, pos, SYMTAB, termVal, termRel, err)) return false;
    if (leadingSign == -1) {
        termVal = -termVal;
        termRel = -termRel;
    }

    while (pos < expr.size()) {
        char op = expr[pos++];
        if (op != '+' && op != '-' && op != '*' && op != '/') {
            err = "Malformed expression '" + expr + "'";
            return false;
        }
        long long rhsVal = 0;
        int rhsRel = 0;
        if (!parseExprAtom(expr, pos, SYMTAB, rhsVal, rhsRel, err)) return false;

        if (op == '*' || op == '/') {
            if (termRel != 0 || rhsRel != 0) {
                err = "Invalid expression: '*' or '/' cannot use relative symbol in '" + expr + "'";
                return false;
            }
            if (op == '/') {
                if (rhsVal == 0) {
                    err = "Division by zero in expression '" + expr + "'";
                    return false;
                }
                termVal /= rhsVal;
            } else {
                termVal *= rhsVal;
            }
        } else {
            totalVal += termVal;
            totalRel += termRel;
            termVal = (op == '-') ? -rhsVal : rhsVal;
            termRel = (op == '-') ? -rhsRel : rhsRel;
        }
    }

    totalVal += termVal;
    totalRel += termRel;

    if (totalRel != 0 && totalRel != 1) {
        err = "Invalid relative expression '" + expr + "'";
        return false;
    }
    outVal = totalVal;
    outIsRelative = (totalRel == 1);
    return true;
}

bool runPass2(AssemblerState& state) {
    bool pass2ErrorFound = false;
    for (ParsedLine& pl : state.parsedProgram) {
        if (pl.isCommentOrBlank) continue;

        auto opIt = OPTAB.find(pl.opcode);
        if (opIt != OPTAB.end()) {
            if (opIt->second.format == 1) {
                if (!encodeFormat1(pl, opIt->second, pl.objectCode, pl.errorMsg)) {
                    pass2ErrorFound = true;
                }
            } else if (opIt->second.format == 2) {
                if (!encodeFormat2(pl, opIt->second, pl.objectCode, pl.errorMsg)) {
                    pass2ErrorFound = true;
                }
            }
        } else if (pl.opcode == "BYTE") {
            int byteSz = 0;
            if (!parseByteConstant(pl.operand, pl.objectCode, byteSz, pl.errorMsg)) {
                pass2ErrorFound = true;
            }
        } else if (pl.opcode == "WORD") {
            long long val = 0;
            bool isRel = false;
            if (!evaluateExpression(pl.operand, state.SYMTAB, val, isRel, pl.errorMsg)) {
                pass2ErrorFound = true;
            } else if (val < -8388608LL || val > 8388607LL) {
                pl.errorMsg = "WORD value out of 24-bit signed range";
                pass2ErrorFound = true;
            } else {
                pl.objectCode = toHex(static_cast<int>(val & 0xFFFFFF), 6);
                pl.modHalfBytes = isRel ? 6 : 0;
            }
        }
    }

    cout << "--- Pass 2: Format 1/2, Data & Literal Encoding ---\n";
    cout << left << setw(5)  << "Line"
         << setw(8)  << "LOCCTR"
         << setw(10) << "Opcode"
         << setw(16) << "Operand"
         << setw(14) << "ObjCode"
         << setw(7)  << "Mod"
         << "Status\n";
    cout << "----------------------------------------------------------------------\n";
    for (const ParsedLine& pl : state.parsedProgram) {
        if (pl.isCommentOrBlank) continue;
        auto opIt = OPTAB.find(pl.opcode);
        bool isFmt12 = (opIt != OPTAB.end() && (opIt->second.format == 1 || opIt->second.format == 2));
        bool isData = (pl.opcode == "BYTE" || pl.opcode == "WORD");

        if (isFmt12 || isData) {
            string modStr = (pl.modHalfBytes > 0) ? ("M(0" + to_string(pl.modHalfBytes) + ")") : "-";
            cout << left << setw(5) << pl.lineNumber
                 << right << uppercase << hex << setw(6) << setfill('0') << pl.address
                 << dec << setfill(' ') << "  "
                 << left << setw(10) << pl.opcode
                 << setw(16) << (pl.operand.empty() ? "-" : pl.operand)
                 << setw(14) << (pl.objectCode.empty() ? "-" : pl.objectCode)
                 << setw(7)  << modStr
                 << (pl.errorMsg.empty() ? "OK" : ("ERROR: " + pl.errorMsg)) << "\n";
        } else if (pl.opcode == "LTORG" || pl.opcode == "END") {
            for (const string& litKey : pl.allocatedLiterals) {
                const LiteralEntry& lit = state.LITTAB[litKey];
                cout << left << setw(5) << "  *"
                     << right << uppercase << hex << setw(6) << setfill('0') << lit.address
                     << dec << setfill(' ') << "  "
                     << left << setw(10) << lit.name
                     << setw(16) << "-"
                     << setw(14) << lit.hexValue
                     << setw(7)  << "-"
                     << "POOL\n";
            }
        }
    }
    cout << "----------------------------------------------------------------------\n\n";

    if (pass2ErrorFound) {
        cerr << "Pass 2 failed due to errors above.\n";
        return false;
    }

    return true;
}

#endif
