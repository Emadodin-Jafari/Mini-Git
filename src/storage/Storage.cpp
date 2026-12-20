#include <climits>
#include <fstream>
#include "Storage.h"
#include "../commands/Commands.h"

static const char* STAGING_PATH = ".minigit/staging.txt";
static const char* STASH_PATH = ".minigit/stash.txt";
static const char* UNDO_PATH = ".minigit/undo.txt";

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
        out << record.id << '|' << record.count << '\n';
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
        size_t pos = line.find('|');
        if (pos == std::string::npos) continue;
        long long id = 0;
        long long count = 0;
        if (!parseNumber(line.substr(0, pos), id)) continue;
        if (!parseNumber(line.substr(pos + 1), count)) continue;
        StashRecord record;
        record.id = static_cast<int>(id);
        record.count = static_cast<int>(count);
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

void loadAll() {
    loadQueue(g_staging, STAGING_PATH);
    loadStash(g_stash, STASH_PATH);
    loadUndo(g_undo, UNDO_PATH);
}

bool saveAll() {
    bool ok = true;
    if (!saveQueue(g_staging, STAGING_PATH)) ok = false;
    if (!saveStash(g_stash, STASH_PATH)) ok = false;
    if (!saveUndo(g_undo, UNDO_PATH)) ok = false;
    return ok;
}
