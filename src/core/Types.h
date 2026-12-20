#pragma once
#include <string>

struct FileEntry {
    std::string name;
    long long size = 0;
};

struct StashRecord {
    int id = 0;
    int count = 0;
};

struct UndoRecord {
    std::string type;
    std::string name;
    int id = 0;
    int count = 0;
};
