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

static int nextStashId() { //creating id for next stash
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

static bool parseManifestLine(const std::string& line, FileEntry& entry, bool& staged) {
    size_t pos = line.find('|');
    if (pos == std::string::npos) return false;
    size_t pos2 = line.find('|', pos + 1);
    std::string sizeText = (pos2 == std::string::npos)
                               ? line.substr(pos + 1)
                               : line.substr(pos + 1, pos2 - pos - 1);
    long long size = 0;
    if (!parseNumber(sizeText, size)) return false;
    entry.name = line.substr(0, pos);
    entry.size = size;
    staged = true;
    if (pos2 != std::string::npos) {
        long long flag = 0;
        if (!parseNumber(line.substr(pos2 + 1), flag)) return false;
        staged = (flag != 0);
    }
    return true;
}

static bool isStaged(const std::string& name) {
    Queue<FileEntry>::Iterator it = g_staging.iterator();
    while (it.hasNext()) {
        if (it.next().name == name) return true;
    }
    return false;
}

static CommitFileNode* findHeadFile(const std::string& name) { //find a file in head commit
    CommitNode* head = g_commits.find(g_headCommit);
    if (head == nullptr) return nullptr;
    CommitFileNode* file = head->files;
    while (file != nullptr) {
        if (file->data.name == name) return file;
        file = file->next;
    }
    return nullptr;
}

static bool isCleanHead(const std::string& name) {
    CommitFileNode* file = findHeadFile(name);
    if (file == nullptr) return false;
    return fileMatchesObject(name, file->data.hash);
}

bool stashCounts(int id, int& total, int& staged) {
    std::ifstream manifest(stashDir(id) / "manifest.txt");
    if (!manifest) return false;
    total = 0;
    staged = 0;
    std::string line;
    while (std::getline(manifest, line)) {
        if (line.empty()) continue;
        FileEntry entry;
        bool isStagedEntry = false;
        if (!parseManifestLine(line, entry, isStagedEntry)) continue;
        ++total;
        if (isStagedEntry) ++staged;
    }
    return true;
}

bool restoreStash(int id) {
    fs::path dir = stashDir(id);
    std::ifstream manifest(dir / "manifest.txt");
    if (!manifest) return false;

    std::string line;
    int total = 0;
    while (std::getline(manifest, line)) {
        if (line.empty()) continue;
        FileEntry parsed;
        bool parsedStaged = false;
        if (!parseManifestLine(line, parsed, parsedStaged)) continue;
        fs::path stored = dir / ("file_" + std::to_string(total));
        if (!fs::exists(stored)) {
            std::cout << "Error: stash files are missing for id " << id << ".\n";
            return false;
        }
        if (fs::exists(parsed.name) && hashFile(parsed.name) != hashFile(stored.string()) &&
            !isCleanHead(parsed.name)) {
            std::cout << "Error: local changes would be overwritten: " << parsed.name << "\n";
            return false;
        }
        ++total;
    }
    manifest.clear();
    manifest.seekg(0);

    int index = 0;
    while (std::getline(manifest, line)) {
        if (line.empty()) continue;
        FileEntry entry;
        bool staged = false;
        if (!parseManifestLine(line, entry, staged)) continue;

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
        if (staged && !isStaged(entry.name)) g_staging.enqueue(entry);
        ++index;
    }
    return true;
}

bool restoreUndoneStash(int id) {
    fs::path dir = stashDir(id);
    std::ifstream manifest(dir / "manifest.txt");
    if (!manifest) return false;

    std::string line;
    int index = 0;
    while (std::getline(manifest, line)) {
        if (line.empty()) continue;
        FileEntry entry;
        bool staged = false;
        if (!parseManifestLine(line, entry, staged)) continue;
        fs::path stored = dir / ("file_" + std::to_string(index));
        if (!fs::exists(stored)) {
            std::cout << "Error: stash files are missing for id " << id << ".\n";
            return false;
        }
        CommitFileNode* headFile = findHeadFile(entry.name);
        bool clean = false;
        if (headFile != nullptr) {
            clean = fileMatchesObject(entry.name, headFile->data.hash);
        } else {
            clean = !fs::exists(entry.name);
        }
        if (clean) {
            std::error_code ec;
            fs::copy_file(stored, entry.name, fs::copy_options::overwrite_existing, ec);
            if (ec) {
                std::cout << "Error: could not restore file: " << entry.name << "\n";
                return false;
            }
        }
        if (staged && !isStaged(entry.name)) {
            std::error_code sizeError;
            long long currentSize = static_cast<long long>(fs::file_size(entry.name, sizeError));
            if (!sizeError) entry.size = currentSize;
            g_staging.enqueue(entry);
        }
        ++index;
    }
    return true;
}

bool restoreOverwritten(int id) {
    fs::path dir = stashDir(id);
    std::ifstream manifest(dir / "manifest.txt");
    if (!manifest) {
        std::cout << "Error: stash files are missing for id " << id << ".\n";
        return false;
    }

    std::string line;
    int checkIndex = 0;
    while (std::getline(manifest, line)) {
        if (line.empty()) continue;
        FileEntry entry;
        bool staged = false;
        if (!parseManifestLine(line, entry, staged)) continue;
        fs::path stored = dir / ("file_" + std::to_string(checkIndex));
        if (fs::exists(entry.name) && hashFile(entry.name) != hashFile(stored.string())) {
            std::cout << "Error: local changes would be overwritten: " << entry.name << "\n";
            return false;
        }
        ++checkIndex;
    }
    manifest.clear();
    manifest.seekg(0);

    int index = 0;
    while (std::getline(manifest, line)) {
        if (line.empty()) continue;
        FileEntry entry;
        bool staged = false;
        if (!parseManifestLine(line, entry, staged)) continue;

        fs::path backup = dir / ("prev_" + std::to_string(index));
        std::error_code ec;
        if (fs::exists(backup)) {
            fs::copy_file(backup, entry.name, fs::copy_options::overwrite_existing, ec);
        } else {
            fs::remove(entry.name, ec);
        }
        if (ec) {
            std::cout << "Error: could not restore file: " << entry.name << "\n";
            return false;
        }
        ++index;
    }
    return true;
}

static bool doStash() {
    Queue<FileEntry> changed;
    Queue<FileEntry>::Iterator stagedIt = g_staging.iterator();
    while (stagedIt.hasNext()) {
        const FileEntry& entry = stagedIt.next();
        if (!fs::exists(entry.name)) {
            std::cout << "Error: file does not exist: " << entry.name << "\n";
            return false;
        }
        changed.enqueue(entry);
    }
    int stagedCount = changed.size();

    CommitNode* head = g_commits.find(g_headCommit);
    if (head != nullptr) {
        CommitFileNode* file = head->files;
        while (file != nullptr) {
            std::string name = file->data.name;
            if (!isStaged(name) && fs::exists(name) && fs::is_regular_file(name)) {
                if (!fileMatchesObject(name, file->data.hash)) {
                    FileEntry entry = file->data;
                    std::error_code sizeError;
                    long long currentSize = static_cast<long long>(fs::file_size(name, sizeError));
                    if (!sizeError) entry.size = currentSize;
                    changed.enqueue(entry);
                }
            }
            file = file->next;
        }
    }

    int total = changed.size();
    if (total == 0) {
        std::cout << "Error: nothing to stash.\n";
        return false;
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
    Queue<FileEntry>::Iterator it = changed.iterator();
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
        manifest << entry.name << '|' << currentSize << '|' << (count < stagedCount ? 1 : 0) << '\n';
        ++count;
    }
    manifest.close();

    Queue<FileEntry>::Iterator resetIt = changed.iterator();
    while (resetIt.hasNext()) {
        const FileEntry& entry = resetIt.next();
        CommitFileNode* headFile = findHeadFile(entry.name);
        std::error_code ec;
        if (headFile != nullptr) {
            if (!restoreObject(headFile->data.hash, entry.name)) {
                std::cout << "Error: could not restore file: " << entry.name << "\n";
                return false;
            }
        } else {
            fs::remove(entry.name, ec);
            if (ec) {
                std::cout << "Error: could not remove file: " << entry.name << "\n";
                return false;
            }
        }
    }

    StashRecord record;
    record.id = id;
    record.count = total;
    record.stagedCount = stagedCount;
    g_stash.push(record);
    g_staging.clear();

    UndoRecord undo;
    undo.type = "stash";
    undo.id = id;
    undo.count = stagedCount;
    g_undo.push(undo);

    std::cout << "Stashed " << total << " file(s) with id " << id << ".\n";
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

    int before = g_staging.size();
    g_stash.pop(record);
    if (!restoreStash(record.id)) {
        g_stash.push(record);
        return false;
    }
    int added = g_staging.size() - before;

    UndoRecord undo;
    undo.type = "stash-pop";
    undo.id = record.id;
    undo.count = added;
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
