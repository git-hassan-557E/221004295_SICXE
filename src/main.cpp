#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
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

int main(int argc, char* argv[]) {
    
    cout << "SIC/XE Two-Pass Assembler\n";
    string inputPath;
    string outputPath;
    bool customOutputProvided = false;

    if (argc >= 2) {
        inputPath = cleanPath(argv[1]);
        if (argc >= 3) {
            outputPath = cleanPath(argv[2]);
            customOutputProvided = true;
        }
    } else {
        cout << "Enter path to input .asm file: ";
        getline(cin, inputPath);
        inputPath = cleanPath(inputPath);
        if (inputPath.empty()) {
            cerr << "No input file provided.\n";
            return 1;
        }
    }

    ifstream inFile(inputPath);
    if (!inFile.is_open()) {
        string parentAttempt = "../" + inputPath;
        inFile.open(parentAttempt);
        if (inFile.is_open()) {
            inputPath = parentAttempt;
        }
    }

    if (!customOutputProvided) {
        outputPath = deriveDefaultObjPath(inputPath);
    }

    cout << "Input Source : " << inputPath << "\n";
    cout << "Target Object: " << outputPath << "\n\n";

    if (!inFile.is_open()) {
        cerr << "Could not open input file " << inputPath << "\n";
        return 1;
    }

    vector<string> sourceLines;
    string line;
    while (getline(inFile, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (sourceLines.empty() && line.size() >= 3 &&
            static_cast<unsigned char>(line[0]) == 0xEF &&
            static_cast<unsigned char>(line[1]) == 0xBB &&
            static_cast<unsigned char>(line[2]) == 0xBF) {
            line.erase(0, 3);
        }
        sourceLines.push_back(line);
    }
    inFile.close();

    if (sourceLines.empty()) {
        cerr << "Input assembly file is empty " << inputPath << "\n";
        return 1;
    }

    
    vector<ParsedLine> parsedProgram;
    bool pass1ErrorFound = false;

    for (size_t i = 0; i < sourceLines.size(); ++i) {
        ParsedLine pl = parseSourceLine(sourceLines[i], static_cast<int>(i + 1));
        if (!pl.errorMsg.empty()) {
            pass1ErrorFound = true;
        }
        parsedProgram.push_back(pl);
    }

    
    string progName = "";
    int startAddr = 0;
    int locctr = 0;
    bool seenFirstStmt = false;
    bool seenEnd = false;
    unordered_map<string, int> SYMTAB;
    vector<string> symOrder;
    unordered_map<string, LiteralEntry> LITTAB;
    vector<string> litOrder;

    // Allocate pending literals at LTORG or END
    auto allocateLiteralPool = [&](ParsedLine& poolLine) {
        for (const string& litKey : litOrder) {
            LiteralEntry& lit = LITTAB[litKey];
            if (lit.address == -1) {
                lit.address = locctr;
                poolLine.allocatedLiterals.push_back(litKey);
                locctr += lit.byteSize;
                if (locctr > 0xFFFFF) {
                    poolLine.errorMsg = "Address overflow beyond FFFFF in literal pool";
                    pass1ErrorFound = true;
                }
            }
        }
    };

    for (ParsedLine& pl : parsedProgram) {
        if (pl.isCommentOrBlank) continue;

        if (seenEnd) {
            pl.errorMsg = "Statement found after END directive";
            pass1ErrorFound = true;
            continue;
        }

        if (!seenFirstStmt && pl.opcode == "START") {
            seenFirstStmt = true;
            progName = pl.label;
            if (!pl.operand.empty()) {
                if (!parseHexValue(pl.operand, startAddr)) {
                    pl.errorMsg = "Invalid hexadecimal START address '" + pl.operand + "'";
                    pass1ErrorFound = true;
                }
            }
            locctr = startAddr;
            pl.address = locctr;
            continue;
        }
        seenFirstStmt = true;
        pl.address = locctr;

        
        if (!pl.label.empty()) {
            if (!isValidSymbolName(pl.label)) {
                pl.errorMsg = "Invalid symbol name '" + pl.label + "'";
                pass1ErrorFound = true;
            } else if (SYMTAB.find(pl.label) != SYMTAB.end()) {
                pl.errorMsg = "Duplicate symbol '" + pl.label + "'";
                pass1ErrorFound = true;
            } else {
                SYMTAB[pl.label] = locctr;
                symOrder.push_back(pl.label);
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
                    string litHex;
                    int litSize = 0;
                    if (!parseByteConstant(pl.operand.substr(1), litHex, litSize, pl.errorMsg)) {
                        pass1ErrorFound = true;
                    } else if (LITTAB.find(litHex) == LITTAB.end()) {
                        LITTAB[litHex] = {pl.operand, litHex, litSize, -1};
                        litOrder.push_back(litHex);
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
        if (locctr > 0xFFFFF) {
            pl.errorMsg = "Address overflow beyond FFFFF";
            pass1ErrorFound = true;
        }
    }

    int programLength = locctr - startAddr;

    cout << "--- Pass 1: LOCCTR & Parsed Source (" << parsedProgram.size() << " lines) ---\n";
    cout << left << setw(5)  << "Line"
         << setw(8)  << "LOCCTR"
         << setw(10) << "Label"
         << setw(4)  << "Ext"
         << setw(10) << "Opcode"
         << setw(18) << "Operand"
         << "Status\n";
    cout << "--------------------------------------------------------------------\n";

    for (const ParsedLine& pl : parsedProgram) {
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
            const LiteralEntry& lit = LITTAB[litKey];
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
    for (const string& sym : symOrder) {
        cout << left << setw(12) << sym
             << right << uppercase << hex << setw(6) << setfill('0') << SYMTAB[sym]
             << dec << setfill(' ') << "\n";
    }
    cout << "------------------------\n\n";

    if (!litOrder.empty()) {
        cout << "--- Pass 1: Literal Table (LITTAB) ---\n";
        cout << left << setw(14) << "Literal"
             << setw(14) << "Hex Value"
             << setw(6)  << "Size"
             << "Address\n";
        cout << "------------------------------------------\n";
        for (const string& litKey : litOrder) {
            const LiteralEntry& lit = LITTAB[litKey];
            cout << left << setw(14) << lit.name
                 << setw(14) << lit.hexValue
                 << setw(6)  << lit.byteSize
                 << right << uppercase << hex << setw(6) << setfill('0') << lit.address
                 << dec << setfill(' ') << "\n";
        }
        cout << "------------------------------------------\n\n";
    }

    cout << "Program Name  : " << (progName.empty() ? "(none)" : progName) << "\n";
    cout << "Start Address : " << right << uppercase << hex << setw(6) << setfill('0') << startAddr << "\n";
    cout << "Program Length: " << right << uppercase << hex << setw(6) << setfill('0') << programLength
         << dec << setfill(' ') << "\n\n";

    if (!seenEnd) {
        cerr << "Missing END directive.\n";
        pass1ErrorFound = true;
    }
    if (pass1ErrorFound) {
        cerr << "Pass 1 failed due to errors above.\n";
        return 1;
    }

    // Pass 2: Format 1 & Format 2 encoding
    bool pass2ErrorFound = false;
    for (ParsedLine& pl : parsedProgram) {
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
    for (const ParsedLine& pl : parsedProgram) {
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
        return 1;
    }

    return 0;
}
