#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <iomanip>
using namespace std;


string deriveDefaultObjPath(const std::string& inputPath) {
    size_t dotPos = inputPath.find_last_of('.');
    size_t slashPos = inputPath.find_last_of("/\\");
    if (dotPos != std::string::npos && (slashPos == std::string::npos || dotPos > slashPos)) {
        return inputPath.substr(0, dotPos) + ".obj";
    }
    return inputPath + ".obj";
}

int main(int argc, char* argv[]) {
    
    cout << "SIC/XE Two-Pass Assembler\n";
    string inputPath;
    string outputPath;

    
    if (argc >= 2) {
        inputPath = argv[1];
        if (argc >= 3) {
            outputPath = argv[2];
        } else {
            outputPath = deriveDefaultObjPath(inputPath);
        }
    } else {
        cout << "Usage: assembler.exe <input.asm> [output.obj]\n";
        cout << "Enter path to input .asm file: ";
        getline(cin, inputPath);
        if (inputPath.empty()) {
            cerr << "[ERROR] No input file provided.\n";
            return 1;
        }
        outputPath = deriveDefaultObjPath(inputPath);
    }

    cout << "[INFO] Input Source : " << inputPath << "\n";
    cout << "[INFO] Target Object: " << outputPath << "\n\n";

    
    ifstream inFile(inputPath);
    if (!inFile.is_open()) {
        cerr << "[ERROR] Could not open input file: " << inputPath << "\n";
        return 1;
    }

    vector<std::string> sourceLines;
    string line;
    while (getline(inFile, line)) {
        
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        sourceLines.push_back(line);
    }
    inFile.close();

    
    cout << "--- Loaded Assembly Source (" << sourceLines.size() << " lines) ---\n";
    for (size_t i = 0; i < sourceLines.size(); ++i) {
        cout << setw(3) << (i + 1) << " | " << sourceLines[i] << "\n";
    }
    cout << "----------------------------------------\n";

    return 0;
}
