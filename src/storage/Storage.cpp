#include <fstream>
#include "Storage.h"
#include "../commands/Commands.h"

static const char* STAGING_PATH = ".minigit/staging.txt";

void saveQueue(const Queue<FileEntry>& q, const std::string& path) {
    std::ofstream out(path);
    Queue<FileEntry>::Iterator it = q.iterator();
    while (it.hasNext()) {
        const FileEntry& entry = it.next();
        out << entry.name << '|' << entry.size << '\n';
    }
}

void loadQueue(Queue<FileEntry>& q, const std::string& path) {
    q.clear();
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        size_t pos = line.find('|');
        if (pos == std::string::npos) continue;
        FileEntry entry;
        entry.name = line.substr(0, pos);
        entry.size = std::stoll(line.substr(pos + 1));
        q.enqueue(entry);
    }
}

void loadAll() {
    loadQueue(g_staging, STAGING_PATH);
}

void saveAll() {
    saveQueue(g_staging, STAGING_PATH);
}
