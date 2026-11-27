#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include "tables.h"
#include "parser.h"
#include "pass1.h"
#include "pass2.h"
#include "objwriter.h"
using namespace std;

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

    AssemblerState state;
    bool parseErrorFound = false;
    for (size_t i = 0; i < sourceLines.size(); ++i) {
        ParsedLine pl = parseSourceLine(sourceLines[i], static_cast<int>(i + 1));
        if (!pl.errorMsg.empty()) {
            parseErrorFound = true;
        }
        state.parsedProgram.push_back(pl);
    }

    if (!runPass1(state, parseErrorFound)) return 1;
    if (!runPass2(state)) return 1;
    if (!writeObjectProgram(state, outputPath)) return 1;

    return 0;
}
