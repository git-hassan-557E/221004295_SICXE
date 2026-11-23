#ifndef PARSER_H
#define PARSER_H

#include <string>
#include <vector>
#include <cctype>
#include "tables.h"
using namespace std;

string cleanPath(string path) {
    while (!path.empty() && (path.front() == ' ' || path.front() == '\t')) {
        path.erase(path.begin());
    }
    while (!path.empty() && (path.back() == ' ' || path.back() == '\t' || path.back() == '\r')) {
        path.pop_back();
    }
    if (path.size() >= 2 && path.front() == '"' && path.back() == '"') {
        path = path.substr(1, path.size() - 2);
    }
    return path;
}

string deriveDefaultObjPath(const string& inputPath) {
    size_t dotPos = inputPath.find_last_of('.');
    size_t slashPos = inputPath.find_last_of("/\\");
    if (dotPos != string::npos && (slashPos == string::npos || dotPos > slashPos)) {
        return inputPath.substr(0, dotPos) + ".obj";
    }
    return inputPath + ".obj";
}

// conv to uppercase
string toUpperStr(string s) {
    for (char& c : s) {
        c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    }
    return s;
}

// bool known op 
bool isKnownOperation(const string& token) {
    if (token.empty()) return false;
    string op = token;
    if (op[0] == '+') {
        if (op.size() == 1) return false;
        op = op.substr(1);
    }
    op = toUpperStr(op);
    return (OPTAB.find(op) != OPTAB.end()) || (DIRECTIVES.find(op) != DIRECTIVES.end());
}

bool isJoinOperator(char c) {
    return (c == ',' || c == '+' || c == '-' || c == '*' || c == '/');
}

// tokenizer
vector<string> tokenizeLine(const string& line, bool& unclosedQuote) {
    vector<string> tokens;
    string current;
    bool inQuotes = false;
    unclosedQuote = false;

    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];

        if (c == '\'') {
            inQuotes = !inQuotes;
            current += c;
            continue;
        }

        if (!inQuotes) {
            
            if (c == '.' && (i == 0 || line[i - 1] == ' ' || line[i - 1] == '\t')) {
                break;
            }
            if (c == ' ' || c == '\t') {
                if (!current.empty()) {
                    tokens.push_back(current);
                    current.clear();
                }
            } else {
                current += c;
            }
        } else {
            current += c; //inside quotes
        }
    }

    if (inQuotes) {
        unclosedQuote = true;
    }
    if (!current.empty()) {
        tokens.push_back(current);
    }
    return tokens;
}

ParsedLine parseSourceLine(const string& rawLine, int lineNumber) {
    ParsedLine pl;
    pl.lineNumber = lineNumber;
    pl.rawLine = rawLine;

    
    size_t firstNonSpace = rawLine.find_first_not_of(" \t");
    if (firstNonSpace == string::npos || rawLine[firstNonSpace] == '.') {
        pl.isCommentOrBlank = true;
        return pl;
    }

    bool startsAtCol1 = (firstNonSpace == 0);
    bool unclosedQuote = false;
    vector<string> tokens = tokenizeLine(rawLine, unclosedQuote);

    if (unclosedQuote) {
        pl.errorMsg = "Unclosed quoted constant on line " + to_string(lineNumber);
        return pl;
    }
    if (tokens.empty()) {
        pl.isCommentOrBlank = true;
        return pl;
    }

    size_t opIndex = 0;

    
    if (tokens.size() >= 2 && isKnownOperation(tokens[1]) && (!isKnownOperation(tokens[0]) || startsAtCol1)) {
        pl.label = tokens[0];
        opIndex = 1;
    } else if ((startsAtCol1 || tokens.size() >= 3) && !isKnownOperation(tokens[0])) {
        pl.label = tokens[0];
        opIndex = 1;
    }

    if (opIndex >= tokens.size()) {
        pl.errorMsg = "Missing operation/mnemonic after label '" + pl.label + "'";
        return pl;
    }

    string rawOp = tokens[opIndex];
    if (!rawOp.empty() && rawOp[0] == '+') {
        pl.isExtended = true;
        pl.opcode = toUpperStr(rawOp.substr(1));
        if (pl.opcode.empty()) {
            pl.errorMsg = "Missing mnemonic after '+' prefix";
            return pl;
        }
        // Extended '+' is only eligible for Format 3/4 instructions
        auto it = OPTAB.find(pl.opcode);
        if (DIRECTIVES.find(pl.opcode) != DIRECTIVES.end() || (it != OPTAB.end() && it->second.format != 3)) {
            pl.errorMsg = "Extended format '+' is not allowed on '" + pl.opcode + "'";
            return pl;
        }
    } else {
        pl.isExtended = false;
        pl.opcode = toUpperStr(rawOp);
    }

    // merge operand tokens connected by comma or exp ops 
    if (opIndex + 1 < tokens.size()) {
        pl.operand = tokens[opIndex + 1];
        for (size_t i = opIndex + 2; i < tokens.size(); ++i) {
            if (isJoinOperator(pl.operand.back()) || isJoinOperator(tokens[i].front())) {
                pl.operand += tokens[i];
            } else {
                pl.errorMsg = "Unexpected extra token '" + tokens[i] + "' in operand field";
                break;
            }
        }
    }

    return pl;
}

bool isValidSymbolName(const string& sym) {
    if (sym.empty() || !isalpha(static_cast<unsigned char>(sym[0]))) return false;
    for (char c : sym) {
        if (!isalnum(static_cast<unsigned char>(c)) && c != '_') return false;
    }
    string upperSym = toUpperStr(sym);
    if (REGTAB.find(upperSym) != REGTAB.end() || OPTAB.find(upperSym) != OPTAB.end() ||
        DIRECTIVES.find(upperSym) != DIRECTIVES.end()) {
        return false;
    }
    return true;
}

bool parseHexValue(const string& s, int& outVal) {
    if (s.empty()) return false;
    int val = 0;
    for (char c : s) {
        val *= 16;
        if (c >= '0' && c <= '9') val += (c - '0');
        else if (c >= 'A' && c <= 'F') val += (c - 'A' + 10);
        else if (c >= 'a' && c <= 'f') val += (c - 'a' + 10);
        else return false;
        if (val > 0xFFFFF) return false;
    }
    outVal = val;
    return true;
}

bool parsePositiveDec(const string& s, int& outVal) {
    if (s.empty()) return false;
    int val = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
        val = val * 10 + (c - '0');
        if (val > 0xFFFFF) return false;
    }
    if (val <= 0) return false;
    outVal = val;
    return true;
}

bool parseByteConstant(const string& spec, string& outHex, int& outSize, string& err) {
    if (spec.size() < 4 || spec[1] != '\'' || spec.back() != '\'') {
        err = "Malformed constant '" + spec + "'";
        return false;
    }
    char type = static_cast<char>(toupper(static_cast<unsigned char>(spec[0])));
    string inner = spec.substr(2, spec.size() - 3);
    if (inner.empty()) {
        err = "Empty constant '" + spec + "'";
        return false;
    }
    outHex.clear();
    if (type == 'C') {
        const char* hexDigits = "0123456789ABCDEF";
        for (unsigned char ch : inner) {
            outHex += hexDigits[(ch >> 4) & 0xF];
            outHex += hexDigits[ch & 0xF];
        }
        outSize = static_cast<int>(inner.size());
        return true;
    } else if (type == 'X') {
        if (inner.size() % 2 != 0) {
            err = "Odd number of hex digits in '" + spec + "'";
            return false;
        }
        for (char c : inner) {
            if (!isxdigit(static_cast<unsigned char>(c))) {
                err = "Invalid hex digit in '" + spec + "'";
                return false;
            }
            outHex += static_cast<char>(toupper(static_cast<unsigned char>(c)));
        }
        outSize = static_cast<int>(inner.size() / 2);
        return true;
    }
    err = "Unknown constant prefix in '" + spec + "'";
    return false;
}

int calcByteConstSize(const string& operand, string& err) {
    string hexVal;
    int byteSize = 0;
    if (!parseByteConstant(operand, hexVal, byteSize, err)) {
        return 0;
    }
    return byteSize;
}

string toHex(int val, int width) {
    const char* hexDigits = "0123456789ABCDEF";
    string out(width, '0');
    for (int i = width - 1; i >= 0; --i) {
        out[i] = hexDigits[val & 0xF];
        val >>= 4;
    }
    return out;
}

bool parseNonNegDec(const string& s, int& outVal) {
    if (s.empty()) return false;
    int val = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
        val = val * 10 + (c - '0');
        if (val > 0xFFFFF) return false;
    }
    outVal = val;
    return true;
}

#endif
