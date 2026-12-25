#include <ctime>
#include <filesystem>
#include <iostream>
#include "Commands.h"

namespace fs = std::filesystem;

CommitList g_commits;

static FileEntry withCurrentSize(const FileEntry& entry) {
    FileEntry stored = entry;
    std::error_code sizeError;
    long long currentSize = static_cast<long long>(fs::file_size(entry.name, sizeError));
    if (!sizeError) stored.size = currentSize;
    return stored;
}

int cmdCommit(const std::string& msg, FileEntry* files, int n) {
    (void)files;
    (void)n;
    if (msg.empty()) {
        std::cout << "Error: commit message must not be empty.\n";
        return 1;
    }
    if (msg.find('\n') != std::string::npos) {
        std::cout << "Error: commit message must not contain a new line.\n";
        return 1;
    }
    if (g_staging.isEmpty()) {
        std::cout << "Error: nothing to commit. Staging area is empty.\n";
        return 1;
    }

    CommitNode* commit = new CommitNode();
    commit->message = msg;
    commit->timestamp = static_cast<long long>(std::time(nullptr));

    Queue<FileEntry>::Iterator it = g_staging.iterator();
    while (it.hasNext()) {
        const FileEntry& entry = it.next();
        if (!fs::exists(entry.name) || !fs::is_regular_file(entry.name)) {
            std::cout << "Error: file does not exist: " << entry.name << "\n";
            delete commit;
            return 1;
        }
        commit->addFile(withCurrentSize(entry));
    }

    commit->id = g_commits.allocateId();
    commit->parent = g_commits.find(g_headCommit);
    if (commit->parent == nullptr) commit->parent = g_commits.tail();
    g_commits.append(commit);
    g_staging.clear();
    recordHeadCommit(commit->id);

    std::cout << "Committed " << commit->fileCount << " file(s) with id " << commit->id
              << ": " << commit->message << "\n";
    return 0;
}
