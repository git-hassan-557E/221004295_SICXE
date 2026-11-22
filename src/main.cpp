#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
#include <cctype>
#include "tables.h"
using namespace std;

// Trim leading/trailing whitespace and surrounding quotes from a file path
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

// Convert a string to uppercase (used for mnemonics, directives, and registers)
string toUpperStr(string s) {
    for (char& c : s) {
        c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    }
    return s;
}

// Check if a token (with optional leading '+') is a known SIC/XE instruction or directive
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

// Quote-aware tokenizer: splits a line into tokens while keeping quoted constants (e.g., C'EOF ') intact
// and merging comma-separated operands (e.g., "A, B" -> "A,B")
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
            // Stop at a comment '.' if it starts a new token
            if (c == '.' && current.empty()) {
                break;
            }
            if (c == ' ' || c == '\t') {
                if (!current.empty()) {
                    // If the current token ends with ',' (like "A," in "COMPR A, B"), keep reading the next part
                    if (current.back() == ',') {
                        continue;
                    }
                    tokens.push_back(current);
                    current.clear();
                }
            } else if (c == ',' && current.empty() && !tokens.empty()) {
                // If user wrote "A ,B" with a space before the comma, attach ',' to the previous token
                current = tokens.back() + ",";
                tokens.pop_back();
            } else {
                current += c;
            }
        } else {
            current += c; // Inside quotes: preserve all spaces and characters literally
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

// Parse one source line into Label, '+' Extended flag, Opcode, and Operand (Approaches A + B)
ParsedLine parseSourceLine(const string& rawLine, int lineNumber) {
    ParsedLine pl;
    pl.lineNumber = lineNumber;
    pl.rawLine = rawLine;

    // Find first non-whitespace character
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

    // Combine Approach A (column 1 check) and Approach B (OPTAB/DIRECTIVES check):
    // A first token is treated as a Label if:
    //  1. tokens[1] is a known operation and (tokens[0] is not a known operation OR starts at column 1), OR
    //  2. The line starts at column 1 and tokens[0] is not a known operation, OR
    //  3. There are 3 or more tokens and tokens[0] is not a known operation (e.g. indented "  LOOP INVALIDOP 5")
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
    } else {
        pl.isExtended = false;
        pl.opcode = toUpperStr(rawOp);
    }

    // Extract operand if present
    if (opIndex + 1 < tokens.size()) {
        pl.operand = tokens[opIndex + 1];
    }

    // Check for unexpected extra tokens after the operand (unless they were comments)
    if (opIndex + 2 < tokens.size()) {
        pl.errorMsg = "Unexpected extra token '" + tokens[opIndex + 2] + "' in operand field";
    }

    return pl;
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
        cout << "Usage: m.exe <input.asm> [output.obj]\n";
        cout << "Enter path to input .asm file: ";
        getline(cin, inputPath);
        inputPath = cleanPath(inputPath);
        if (inputPath.empty()) {
            cerr << "[ERROR] No input file provided.\n";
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
        cerr << "[ERROR] Could not open input file: " << inputPath << "\n";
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
        cerr << "[ERROR] Input assembly file is empty: " << inputPath << "\n";
        return 1;
    }

    // Parse all source lines
    vector<ParsedLine> parsedProgram;
    bool parseErrorFound = false;

    for (size_t i = 0; i < sourceLines.size(); ++i) {
        ParsedLine pl = parseSourceLine(sourceLines[i], static_cast<int>(i + 1));
        if (!pl.errorMsg.empty()) {
            parseErrorFound = true;
        }
        parsedProgram.push_back(pl);
    }

    // Display parsed lines table
    cout << "--- Parsed Source Lines (" << parsedProgram.size() << " lines) ---\n";
    cout << left << setw(5) << "Line"
         << setw(10) << "Label"
         << setw(4)  << "Ext"
         << setw(10) << "Opcode"
         << setw(18) << "Operand"
         << "Status\n";
    cout << "------------------------------------------------------------\n";

    for (const ParsedLine& pl : parsedProgram) {
        if (pl.isCommentOrBlank) {
            cout << left << setw(5) << pl.lineNumber
                 << setw(42) << "[Comment / Blank Line]"
                 << "SKIP\n";
            continue;
        }
        cout << left << setw(5)  << pl.lineNumber
             << setw(10) << (pl.label.empty() ? "-" : pl.label)
             << setw(4)  << (pl.isExtended ? "+" : "-")
             << setw(10) << pl.opcode
             << setw(18) << (pl.operand.empty() ? "-" : pl.operand)
             << (pl.errorMsg.empty() ? "OK" : ("ERROR: " + pl.errorMsg)) << "\n";
    }
    cout << "------------------------------------------------------------\n";

    if (parseErrorFound) {
        cerr << "[ERROR] Parsing failed due to syntax errors above.\n";
        return 1;
    }

    return 0;
}
