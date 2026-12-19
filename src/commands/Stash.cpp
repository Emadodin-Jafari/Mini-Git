#include <filesystem>
#include <fstream>
#include <iostream>
#include "Commands.h"

namespace fs = std::filesystem;

Stack<StashRecord> g_stash;

static fs::path stashDir(int id) {
    return fs::path(".minigit/stash") / std::to_string(id);
}

static bool doStash() {
    if (g_staging.isEmpty()) {
        std::cout << "Error: staging area is empty.\n";
        return false;
    }

    Queue<FileEntry>::Iterator check = g_staging.iterator();
    while (check.hasNext()) {
        const FileEntry& entry = check.next();
        if (!fs::exists(entry.name)) {
            std::cout << "Error: file does not exist: " << entry.name << "\n";
            return false;
        }
    }

    int id = g_stash.size() + 1;
    fs::path dir = stashDir(id);
    fs::remove_all(dir);
    fs::create_directories(dir);

    std::ofstream manifest(dir / "manifest.txt");
    int count = 0;
    Queue<FileEntry>::Iterator it = g_staging.iterator();
    while (it.hasNext()) {
        const FileEntry& entry = it.next();
        fs::copy_file(entry.name, dir / ("file_" + std::to_string(count)),
                      fs::copy_options::overwrite_existing);
        manifest << entry.name << '|' << entry.size << '\n';
        ++count;
    }

    StashRecord record;
    record.id = id;
    record.count = count;
    g_stash.push(record);
    g_staging.clear();
    std::cout << "Stashed " << count << " file(s) with id " << id << ".\n";
    return true;
}

static bool doStashPop() {
    StashRecord record;
    if (!g_stash.top(record)) {
        std::cout << "Error: stash stack is empty.\n";
        return false;
    }
    g_stash.pop(record);

    fs::path dir = stashDir(record.id);
    std::ifstream manifest(dir / "manifest.txt");
    g_staging.clear();
    std::string line;
    int index = 0;
    while (std::getline(manifest, line)) {
        if (line.empty()) continue;
        size_t pos = line.find('|');
        if (pos == std::string::npos) continue;
        FileEntry entry;
        entry.name = line.substr(0, pos);
        entry.size = std::stoll(line.substr(pos + 1));
        fs::copy_file(dir / ("file_" + std::to_string(index)), entry.name,
                      fs::copy_options::overwrite_existing);
        g_staging.enqueue(entry);
        ++index;
    }

    std::cout << "Restored stash " << record.id << " to the working folder and staging area.\n";
    return true;
}

int cmdStash() {
    if (!doStash()) return 1;
    return 0;
}

int cmdStashPop() {
    if (!doStashPop()) return 1;
    return 0;
}
