#ifndef OBJWRITER_H
#define OBJWRITER_H

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include "tables.h"
#include "parser.h"
using namespace std;

struct ObjItem {
    int address;
    string hexCode;
};

void pushObjChunks(vector<ObjItem>& items, int startAddr, const string& hexCode) {
    size_t pos = 0;
    while (pos < hexCode.size()) {
        size_t len = min<size_t>(60, hexCode.size() - pos); 
        items.push_back({startAddr + static_cast<int>(pos / 2), hexCode.substr(pos, len)});
        pos += len;
    }
}

bool writeObjectProgram(const AssemblerState& state, const string& outputPath) {
    vector<string> records;

    //Header (H) record 
    string paddedName = state.progName;
    if (paddedName.size() > 6) paddedName = paddedName.substr(0, 6);
    while (paddedName.size() < 6) paddedName += ' ';
    records.push_back("H^" + paddedName + "^" + toHex(state.startAddr, 6) + "^" + toHex(state.programLength, 6));

    //Text (T) records
    vector<ObjItem> items;
    for (const ParsedLine& pl : state.parsedProgram) {
        if (pl.isCommentOrBlank) continue;
        if (!pl.objectCode.empty()) {
            pushObjChunks(items, pl.address, pl.objectCode);
        }
        if (pl.opcode == "LTORG" || pl.opcode == "END") {
            for (const string& litKey : pl.allocatedLiterals) {
                const LiteralEntry& lit = state.LITTAB.at(litKey);
                pushObjChunks(items, lit.address, lit.hexValue);
            }
        }
    }

    int curStart = 0;
    int curBytes = 0;
    vector<string> curGroups;
    auto flushTextRecord = [&]() {
        if (curBytes == 0) return;
        string rec = "T^" + toHex(curStart, 6) + "^" + toHex(curBytes, 2);
        for (const string& grp : curGroups) {
            rec += "^" + grp;
        }
        records.push_back(rec);
        curBytes = 0;
        curGroups.clear();
    };

    for (const ObjItem& item : items) {
        int itemBytes = static_cast<int>(item.hexCode.size() / 2);
        if (curBytes > 0 && (item.address != curStart + curBytes || curBytes + itemBytes > 30)) {
            flushTextRecord();
        }
        if (curBytes == 0) {
            curStart = item.address;
        }
        curGroups.push_back(item.hexCode);
        curBytes += itemBytes;
    }
    flushTextRecord();

    //Modification (M) records
    for (const ParsedLine& pl : state.parsedProgram) {
        if (pl.isCommentOrBlank) continue;
        if (pl.modHalfBytes == 5) {
            int offset = (pl.address + 1) - state.startAddr;
            records.push_back("M^" + toHex(offset, 6) + "^05");
        } else if (pl.modHalfBytes == 6) {
            int offset = pl.address - state.startAddr;
            records.push_back("M^" + toHex(offset, 6) + "^06");
        }
    }

    //End (E) record
    int entry = (state.entryAddr >= 0) ? state.entryAddr : state.startAddr;
    records.push_back("E^" + toHex(entry, 6));

    ofstream outFile(outputPath);
    if (!outFile.is_open()) {
        cerr << "Could not open output object file: " << outputPath << "\n";
        return false;
    }

    cout << "--- Generated Object Program (" << outputPath << ") ---\n";
    for (const string& rec : records) {
        outFile << rec << "\n";
        cout << rec << "\n";
    }
    cout << "----------------------------------------\n";

    outFile.close();
    if (outFile.fail()) {
        cerr << "Failed while writing object file: " << outputPath << "\n";
        return false;
    }
    return true;
}

#endif
