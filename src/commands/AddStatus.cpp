#include <filesystem>
#include <iostream>
#include "Commands.h"

namespace fs = std::filesystem;

Queue<FileEntry> g_staging;

int cmdAdd(const std::string& filename) {
    if (filename.find('|') != std::string::npos || filename.find('\n') != std::string::npos) {
        std::cout << "Error: file name must not contain '|' or a new line.\n";
        return 1;
    }
    if (!fs::exists(filename) || !fs::is_regular_file(filename)) {
        std::cout << "Error: file does not exist: " << filename << "\n";
        return 1;
    }

    Queue<FileEntry>::Iterator it = g_staging.iterator();
    while (it.hasNext()) {
        if (it.next().name == filename) {
            std::cout << "Error: file is already staged: " << filename << "\n";
            return 1;
        }
    }

    FileEntry entry;
    entry.name = filename;
    entry.size = static_cast<long long>(fs::file_size(filename));
    g_staging.enqueue(entry);

    UndoRecord record;
    record.type = "add";
    record.name = filename;
    g_undo.push(record);

    std::cout << "Staged: " << entry.name << " (" << entry.size << " bytes)\n";
    return 0;
}

int cmdStatus() {
    if (g_staging.isEmpty()) {
        std::cout << "Staging area is empty.\n";
        return 0;
    }
    std::cout << "Staging area:\n";
    Queue<FileEntry>::Iterator it = g_staging.iterator();
    while (it.hasNext()) {
        const FileEntry& entry = it.next();
        std::cout << "  " << entry.name << " (" << entry.size << " bytes)\n";
    }
    return 0;
}
