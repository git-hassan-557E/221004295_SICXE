#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
#include "tables.h"
using namespace std;

// trim space or quotes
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
    //check parent dir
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
        // UTF-8 check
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

    cout << "--- Loaded Assembly Source (" << sourceLines.size() << " lines) ---\n";
    for (size_t i = 0; i < sourceLines.size(); ++i) {
        cout << setw(3) << (i + 1) << " | " << sourceLines[i] << "\n";
    }
    cout << "----------------------------------------\n\n";

    //verify optab/regtab
    cout << "OPTAB initialized with " << OPTAB.size() << " mnemonics.\n";
    cout << "REGTAB initialized with " << REGTAB.size() << " registers.\n";
    vector<string> sampleOps = {"NORM", "COMPR", "LDA", "STA", "JSUB", "RSUB"};
    cout << "--- Sample OPTAB Lookup Verification ---\n";
    for (const string& op : sampleOps) {
        auto it = OPTAB.find(op);
        if (it != OPTAB.end()) {
            cout << "  " << left << setw(8) << op << right
                 << " -> Opcode: 0x" << uppercase << hex << setw(2) << setfill('0') << it->second.opcode
                 << dec << setfill(' ') << ", Format: " << (it->second.format == 3 ? "3/4" : to_string(it->second.format)) << "\n";
        }
    }
    cout << "----------------------------------------\n";

    return 0;
}
