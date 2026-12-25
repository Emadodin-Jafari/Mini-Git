#include <climits>
#include <filesystem>
#include <fstream>
#include "Storage.h"
#include "../commands/Commands.h"

namespace fs = std::filesystem;

static const char* STAGING_PATH = ".minigit/staging.txt";
static const char* STASH_PATH = ".minigit/stash.txt";
static const char* UNDO_PATH = ".minigit/undo.txt";
static const char* COMMITS_PATH = ".minigit/commits.txt";
static const char* BRANCHES_PATH = ".minigit/branches.txt";
static const char* HEAD_PATH = ".minigit/head.txt";
static const char* OBJECTS_DIR = ".minigit/objects";

bool parseNumber(const std::string& text, long long& out) {
    if (text.empty()) return false;
    long long value = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (c < '0' || c > '9') return false;
        long long digit = c - '0';
        if (value > (LLONG_MAX - digit) / 10) return false;
        value = value * 10 + digit;
    }
    out = value;
    return true;
}

std::string hashFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return "";
    unsigned long long hash = 14695981039346656037ULL;
    char c = 0;
    while (in.get(c)) {
        hash ^= static_cast<unsigned char>(c);
        hash *= 1099511628211ULL;
    }
    const char* digits = "0123456789abcdef";
    std::string text;
    for (int i = 15; i >= 0; --i) {
        text += digits[(hash >> (i * 4)) & 0xF];
    }
    return text;
}

static fs::path objectPath(const std::string& hash) {
    return fs::path(OBJECTS_DIR) / hash;
}

bool objectExists(const std::string& hash) {
    if (hash.empty()) return false;
    std::error_code ec;
    return fs::exists(objectPath(hash), ec);
}

bool fileMatchesObject(const std::string& path, const std::string& hash) {
    if (!objectExists(hash)) return false;
    if (!fs::exists(path)) return false;
    std::string fileHash = hashFile(path);
    std::string objectHash = hashFile(objectPath(hash).string());
    return !fileHash.empty() && fileHash == objectHash;
}

bool storeObject(const std::string& hash, const std::string& sourcePath) {
    if (hash.empty()) return false;
    std::error_code ec;
    fs::create_directories(OBJECTS_DIR, ec);
    if (ec) return false;
    fs::path target = objectPath(hash);
    if (fs::exists(target, ec)) return true;
    fs::copy_file(sourcePath, target, fs::copy_options::overwrite_existing, ec);
    return !ec;
}

bool restoreObject(const std::string& hash, const std::string& targetPath) {
    if (hash.empty()) return false;
    std::error_code ec;
    fs::path source = objectPath(hash);
    if (!fs::exists(source, ec)) return false;
    fs::path target(targetPath);
    if (target.has_parent_path()) {
        fs::create_directories(target.parent_path(), ec);
        if (ec) return false;
    }
    fs::copy_file(source, target, fs::copy_options::overwrite_existing, ec);
    return !ec;
}

bool saveQueue(const Queue<FileEntry>& q, const std::string& path) {
    std::ofstream out(path);
    if (!out) return false;
    Queue<FileEntry>::Iterator it = q.iterator();
    while (it.hasNext()) {
        const FileEntry& entry = it.next();
        out << entry.name << '|' << entry.size << '\n';
    }
    return static_cast<bool>(out);
}

void loadQueue(Queue<FileEntry>& q, const std::string& path) {
    std::ifstream in(path);
    if (!in) return;
    q.clear();
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        size_t pos = line.find('|');
        if (pos == std::string::npos) continue;
        long long size = 0;
        if (!parseNumber(line.substr(pos + 1), size)) continue;
        FileEntry entry;
        entry.name = line.substr(0, pos);
        entry.size = size;
        q.enqueue(entry);
    }
}

bool saveStash(const Stack<StashRecord>& s, const std::string& path) {
    std::ofstream out(path);
    if (!out) return false;
    Stack<StashRecord>::Iterator it = s.iterator();
    while (it.hasNext()) {
        const StashRecord& record = it.next();
        out << record.id << '|' << record.count << '|' << record.stagedCount << '\n';
    }
    return static_cast<bool>(out);
}

void loadStash(Stack<StashRecord>& s, const std::string& path) {
    std::ifstream in(path);
    if (!in) return;
    s.clear();
    Stack<StashRecord> temp;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        size_t first = line.find('|');
        if (first == std::string::npos) continue;
        size_t second = line.find('|', first + 1);
        std::string countText = (second == std::string::npos)
                                    ? line.substr(first + 1)
                                    : line.substr(first + 1, second - first - 1);
        long long id = 0;
        long long count = 0;
        long long staged = 0;
        if (!parseNumber(line.substr(0, first), id)) continue;
        if (!parseNumber(countText, count)) continue;
        if (second == std::string::npos) {
            staged = count;
        } else if (!parseNumber(line.substr(second + 1), staged)) {
            continue;
        }
        StashRecord record;
        record.id = static_cast<int>(id);
        record.count = static_cast<int>(count);
        record.stagedCount = static_cast<int>(staged);
        temp.push(record);
    }
    StashRecord record;
    while (temp.pop(record)) {
        s.push(record);
    }
}

bool saveUndo(const Stack<UndoRecord>& s, const std::string& path) {
    std::ofstream out(path);
    if (!out) return false;
    Stack<UndoRecord>::Iterator it = s.iterator();
    while (it.hasNext()) {
        const UndoRecord& record = it.next();
        out << record.type << '|' << record.name << '|' << record.id << '|' << record.count << '\n';
    }
    return static_cast<bool>(out);
}

void loadUndo(Stack<UndoRecord>& s, const std::string& path) {
    std::ifstream in(path);
    if (!in) return;
    s.clear();
    Stack<UndoRecord> temp;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        size_t first = line.find('|');
        if (first == std::string::npos) continue;
        size_t second = line.find('|', first + 1);
        if (second == std::string::npos) continue;
        size_t third = line.find('|', second + 1);
        if (third == std::string::npos) continue;
        long long id = 0;
        long long count = 0;
        if (!parseNumber(line.substr(second + 1, third - second - 1), id)) continue;
        if (!parseNumber(line.substr(third + 1), count)) continue;

        UndoRecord record;
        record.type = line.substr(0, first);
        record.name = line.substr(first + 1, second - first - 1);
        record.id = static_cast<int>(id);
        record.count = static_cast<int>(count);
        temp.push(record);
    }
    UndoRecord record;
    while (temp.pop(record)) {
        s.push(record);
    }
}

bool saveCommits(const CommitList& list, const std::string& path) {
    std::ofstream out(path);
    if (!out) return false;
    CommitList::Iterator it = list.iterator();
    while (it.hasNext()) {
        CommitNode* node = it.next();
        long long parentId = (node->parent != nullptr) ? node->parent->id : 0;
        out << "C|" << node->id << '|' << parentId << '|' << node->timestamp << '|'
            << node->message << '\n';
        CommitFileNode* file = node->files;
        while (file != nullptr) {
            out << "F|" << file->data.name << '|' << file->data.size << '|'
                << file->data.hash << '\n';
            file = file->next;
        }
    }
    return static_cast<bool>(out);
}

void loadCommits(CommitList& list, const std::string& path) {
    std::ifstream in(path);
    if (!in) return;
    list.clear();
    CommitNode* current = nullptr;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        if (line.compare(0, 2, "C|") == 0) {
            current = nullptr;
            size_t pos1 = line.find('|', 2);
            if (pos1 == std::string::npos) continue;
            size_t pos2 = line.find('|', pos1 + 1);
            if (pos2 == std::string::npos) continue;
            size_t pos3 = line.find('|', pos2 + 1);
            if (pos3 == std::string::npos) continue;

            long long id = 0;
            long long parentId = 0;
            long long timestamp = 0;
            if (!parseNumber(line.substr(2, pos1 - 2), id)) continue;
            if (!parseNumber(line.substr(pos1 + 1, pos2 - pos1 - 1), parentId)) continue;
            if (!parseNumber(line.substr(pos2 + 1, pos3 - pos2 - 1), timestamp)) continue;

            CommitNode* node = new CommitNode();
            node->id = static_cast<int>(id);
            node->timestamp = timestamp;
            node->message = line.substr(pos3 + 1);
            if (parentId > 0) {
                node->parent = list.find(static_cast<int>(parentId));
            }
            list.append(node);
            current = node;
            continue;
        }
        if (line.compare(0, 2, "F|") == 0) {
            if (current == nullptr) continue;
            size_t pos = line.find('|', 2);
            if (pos == std::string::npos) continue;
            size_t pos2 = line.find('|', pos + 1);
            std::string sizeText = (pos2 == std::string::npos)
                                       ? line.substr(pos + 1)
                                       : line.substr(pos + 1, pos2 - pos - 1);
            long long size = 0;
            if (!parseNumber(sizeText, size)) continue;
            FileEntry entry;
            entry.name = line.substr(2, pos - 2);
            entry.size = size;
            if (pos2 != std::string::npos) entry.hash = line.substr(pos2 + 1);
            current->addFile(entry);
            continue;
        }
    }
}

bool saveBranches(const BranchList& list, const std::string& path) {
    std::ofstream out(path);
    if (!out) return false;
    BranchList::Iterator it = list.iterator();
    while (it.hasNext()) {
        BranchNode* node = it.next();
        out << "B|" << node->name << '|' << node->commitId << '\n';
    }
    return static_cast<bool>(out);
}

void loadBranches(BranchList& list, const std::string& path) {
    std::ifstream in(path);
    if (!in) return;
    list.clear();
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        if (line.compare(0, 2, "B|") != 0) continue;
        size_t pos = line.find('|', 2);
        if (pos == std::string::npos) continue;
        long long commitId = 0;
        if (!parseNumber(line.substr(pos + 1), commitId)) continue;
        std::string name = line.substr(2, pos - 2);
        if (name.empty() || list.find(name) != nullptr) continue;
        list.append(new BranchNode(name, static_cast<int>(commitId)));
    }
}

bool saveHead(const std::string& path) {
    std::ofstream out(path);
    if (!out) return false;
    out << g_currentBranch << '|' << g_headCommit << '\n';
    return static_cast<bool>(out);
}

void loadHead(const std::string& path) {
    std::ifstream in(path);
    if (!in) return;
    std::string line;
    if (!std::getline(in, line)) return;
    size_t pos = line.find('|');
    if (pos == std::string::npos) return;
    long long commitId = 0;
    if (!parseNumber(line.substr(pos + 1), commitId)) return;
    g_currentBranch = line.substr(0, pos);
    g_headCommit = static_cast<int>(commitId);
}

void loadAll() {
    loadQueue(g_staging, STAGING_PATH);
    loadStash(g_stash, STASH_PATH);
    loadUndo(g_undo, UNDO_PATH);
    loadCommits(g_commits, COMMITS_PATH);
    loadBranches(g_branches, BRANCHES_PATH);
    loadHead(HEAD_PATH);
    normalizeHead();
}

bool saveAll() {
    bool ok = true;
    if (!saveQueue(g_staging, STAGING_PATH)) ok = false;
    if (!saveStash(g_stash, STASH_PATH)) ok = false;
    if (!saveUndo(g_undo, UNDO_PATH)) ok = false;
    if (!saveCommits(g_commits, COMMITS_PATH)) ok = false;
    if (!saveBranches(g_branches, BRANCHES_PATH)) ok = false;
    if (!saveHead(HEAD_PATH)) ok = false;
    return ok;
}
