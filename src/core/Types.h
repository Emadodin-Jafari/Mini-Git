#pragma once
#include <string>

struct FileEntry {
    std::string name;
    long long size = 0;
    std::string hash;
};

struct StashRecord {
    int id = 0;
    int count = 0;
    int stagedCount = 0;
};

struct UndoRecord {
    std::string type;
    std::string name;
    int id = 0;
    int count = 0;
};
