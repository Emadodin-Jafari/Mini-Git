#include <ctime>
#include <filesystem>
#include <iostream>
#include "Commands.h"
#include "../storage/Storage.h"

namespace fs = std::filesystem;

CommitList g_commits;

static CommitFileNode* findCommitFile(CommitNode* commit, const std::string& name) {
    CommitFileNode* file = commit->files;
    while (file != nullptr) {
        if (file->data.name == name) return file;
        file = file->next;
    }
    return nullptr;
}

int cmdCommit(const std::string& msg) {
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
    commit->parent = g_commits.find(g_headCommit);
    if (commit->parent != nullptr) {
        CommitFileNode* parentFile = commit->parent->files;
        while (parentFile != nullptr) {
            commit->addFile(parentFile->data);
            parentFile = parentFile->next;
        }
    }

    Queue<FileEntry>::Iterator it = g_staging.iterator();
    while (it.hasNext()) {
        const FileEntry& entry = it.next();
        if (!fs::exists(entry.name) || !fs::is_regular_file(entry.name)) {
            std::cout << "Error: file does not exist: " << entry.name << "\n";
            delete commit;
            return 1;
        }
        std::string hash = hashFile(entry.name);
        if (hash.empty()) {
            std::cout << "Error: could not read file: " << entry.name << "\n";
            delete commit;
            return 1;
        }
        if (!storeObject(hash, entry.name)) {
            std::cout << "Error: could not save file: " << entry.name << "\n";
            delete commit;
            return 1;
        }
        FileEntry stored = entry;
        stored.hash = hash;
        std::error_code sizeError;
        long long currentSize = static_cast<long long>(fs::file_size(entry.name, sizeError));
        if (!sizeError) stored.size = currentSize;
        CommitFileNode* existing = findCommitFile(commit, stored.name);
        if (existing != nullptr) {
            existing->data = stored;
        } else {
            commit->addFile(stored);
        }
    }

    commit->id = g_commits.allocateId();

    UndoRecord undo;
    undo.type = "commit";
    undo.id = commit->id;
    undo.count = commit->fileCount;
    undo.name = ".minigit/undo_commit_" + std::to_string(commit->id) + ".txt";
    if (!saveQueue(g_staging, undo.name)) {
        std::cout << "Error: could not save Mini-Git data.\n";
        delete commit;
        return 1;
    }

    g_commits.append(commit);
    g_staging.clear();
    recordHeadCommit(commit->id);
    g_undo.push(undo);

    std::cout << "Committed " << commit->fileCount << " file(s) with id " << commit->id
              << ": " << commit->message << "\n";
    return 0;
}
