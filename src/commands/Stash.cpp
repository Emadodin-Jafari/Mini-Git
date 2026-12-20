#include <filesystem>
#include <fstream>
#include <iostream>
#include "Commands.h"
#include "../storage/Storage.h"

namespace fs = std::filesystem;

Stack<StashRecord> g_stash;

static fs::path stashDir(int id) {
    return fs::path(".minigit/stash") / std::to_string(id);
}

static int nextStashId() {
    int maxId = 0;
    if (fs::exists(".minigit/stash")) {
        for (const fs::directory_entry& item : fs::directory_iterator(".minigit/stash")) {
            long long number = 0;
            if (parseNumber(item.path().filename().string(), number) && number > maxId) {
                maxId = static_cast<int>(number);
            }
        }
    }
    return maxId + 1;
}

bool restoreStash(int id) {
    fs::path dir = stashDir(id);
    std::ifstream manifest(dir / "manifest.txt");
    if (!manifest) return false;

    std::string line;
    int total = 0;
    while (std::getline(manifest, line)) {
        if (line.empty()) continue;
        if (line.find('|') == std::string::npos) continue;
        if (!fs::exists(dir / ("file_" + std::to_string(total)))) {
            std::cout << "Error: stash files are missing for id " << id << ".\n";
            return false;
        }
        ++total;
    }
    manifest.clear();
    manifest.seekg(0);

    int index = 0;
    while (std::getline(manifest, line)) {
        if (line.empty()) continue;
        size_t pos = line.find('|');
        if (pos == std::string::npos) continue;

        FileEntry entry;
        entry.name = line.substr(0, pos);
        long long size = 0;
        if (!parseNumber(line.substr(pos + 1), size)) continue;
        entry.size = size;

        fs::path backup = dir / ("prev_" + std::to_string(index));
        std::error_code ec;
        if (fs::exists(entry.name)) {
            fs::copy_file(entry.name, backup, fs::copy_options::overwrite_existing, ec);
            if (ec) {
                std::cout << "Error: could not back up file: " << entry.name << "\n";
                return false;
            }
        } else {
            fs::remove(backup, ec);
        }

        fs::copy_file(dir / ("file_" + std::to_string(index)), entry.name,
                      fs::copy_options::overwrite_existing, ec);
        if (ec) {
            std::cout << "Error: could not restore file: " << entry.name << "\n";
            return false;
        }
        g_staging.enqueue(entry);
        ++index;
    }
    return true;
}

bool restoreOverwritten(int id) {
    fs::path dir = stashDir(id);
    std::ifstream manifest(dir / "manifest.txt");
    if (!manifest) return false;

    std::string line;
    int index = 0;
    while (std::getline(manifest, line)) {
        if (line.empty()) continue;
        size_t pos = line.find('|');
        if (pos == std::string::npos) continue;

        std::string name = line.substr(0, pos);
        fs::path backup = dir / ("prev_" + std::to_string(index));
        std::error_code ec;
        if (fs::exists(backup)) {
            fs::copy_file(backup, name, fs::copy_options::overwrite_existing, ec);
        } else {
            fs::remove(name, ec);
        }
        if (ec) {
            std::cout << "Error: could not restore file: " << name << "\n";
            return false;
        }
        ++index;
    }
    return true;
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

    int id = nextStashId();
    fs::path dir = stashDir(id);
    fs::create_directories(dir);

    std::ofstream manifest(dir / "manifest.txt");
    if (!manifest) {
        std::cout << "Error: could not create stash manifest.\n";
        return false;
    }
    int count = 0;
    Queue<FileEntry>::Iterator it = g_staging.iterator();
    while (it.hasNext()) {
        const FileEntry& entry = it.next();
        std::error_code ec;
        fs::copy_file(entry.name, dir / ("file_" + std::to_string(count)),
                      fs::copy_options::overwrite_existing, ec);
        if (ec) {
            std::cout << "Error: could not save file: " << entry.name << "\n";
            return false;
        }
        std::error_code sizeError;
        long long currentSize = static_cast<long long>(fs::file_size(entry.name, sizeError));
        if (sizeError) currentSize = entry.size;
        manifest << entry.name << '|' << currentSize << '\n';
        ++count;
    }
    manifest.close();

    StashRecord record;
    record.id = id;
    record.count = count;
    g_stash.push(record);
    g_staging.clear();

    UndoRecord undo;
    undo.type = "stash";
    undo.id = id;
    undo.count = count;
    g_undo.push(undo);

    std::cout << "Stashed " << count << " file(s) with id " << id << ".\n";
    return true;
}

static bool doStashPop() {
    StashRecord record;
    if (!g_stash.top(record)) {
        std::cout << "Error: stash stack is empty.\n";
        return false;
    }
    if (!fs::exists(stashDir(record.id) / "manifest.txt")) {
        std::cout << "Error: stash files are missing for id " << record.id << ".\n";
        return false;
    }

    g_stash.pop(record);
    if (!restoreStash(record.id)) {
        g_stash.push(record);
        return false;
    }

    UndoRecord undo;
    undo.type = "stash-pop";
    undo.id = record.id;
    undo.count = record.count;
    g_undo.push(undo);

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
