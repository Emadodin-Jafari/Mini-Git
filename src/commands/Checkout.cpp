#include <climits>
#include <filesystem>
#include <iostream>
#include "Commands.h"
#include "../storage/Storage.h"

namespace fs = std::filesystem;

static CommitFileNode* findCommitFile(const CommitNode* commit, const std::string& name) { //searching for a file in commit
    if (commit == nullptr) return nullptr;
    CommitFileNode* file = commit->files;
    while (file != nullptr) {
        if (file->data.name == name) return file;
        file = file->next;
    }
    return nullptr;
}

int cmdCheckout(const std::string& idText) {
    long long parsed = 0;
    if (!parseNumber(idText, parsed) || parsed <= 0 || parsed > INT_MAX) {
        std::cout << "Error: invalid commit id: " << idText << "\n";
        return 1;
    }
    CommitNode* target = g_commits.find(static_cast<int>(parsed));
    if (target == nullptr) {
        std::cout << "Error: commit not found: " << idText << "\n";
        return 1;
    }
    CommitNode* previous = g_commits.find(g_headCommit);

    Queue<FileEntry>::Iterator staged = g_staging.iterator();
    while (staged.hasNext()) {
        const FileEntry& entry = staged.next();
        CommitFileNode* headFile = findCommitFile(previous, entry.name);
        if (headFile == nullptr || !fileMatchesObject(entry.name, headFile->data.hash)) {
            std::cout << "Error: staged changes would be lost. Commit or stash them first.\n";
            return 1;
        }
    }

    if (previous != nullptr) {
        CommitFileNode* oldFile = previous->files;
        while (oldFile != nullptr) {
            if (fs::exists(oldFile->data.name) &&
                !fileMatchesObject(oldFile->data.name, oldFile->data.hash)) {
                std::cout << "Error: local changes would be lost. Commit or stash them first.\n";
                return 1;
            }
            oldFile = oldFile->next;
        }
    }

    CommitFileNode* file = target->files;
    while (file != nullptr) {
        if (!objectExists(file->data.hash)) {
            std::cout << "Error: file content is missing for: " << file->data.name << "\n";
            return 1;
        }
        if (findCommitFile(previous, file->data.name) == nullptr &&
            fs::exists(file->data.name) &&
            !fileMatchesObject(file->data.name, file->data.hash)) {
            std::cout << "Error: local file would be overwritten: " << file->data.name << "\n";
            return 1;
        }
        file = file->next;
    }

    if (previous != nullptr) {//Removing files that were present in the previous commit but are not in the target commit
        CommitFileNode* oldFile = previous->files;
        while (oldFile != nullptr) {
            if (findCommitFile(target, oldFile->data.name) == nullptr &&
                fs::exists(oldFile->data.name)) {
                std::error_code ec;
                fs::remove(oldFile->data.name, ec);
                if (ec) {
                    std::cout << "Error: could not remove file: " << oldFile->data.name << "\n";
                    return 1;
                }
            }
            oldFile = oldFile->next;
        }
    }

    file = target->files;
    while (file != nullptr) {
        if (!restoreObject(file->data.hash, file->data.name)) {
            std::cout << "Error: could not restore file: " << file->data.name << "\n";
            return 1;
        }
        file = file->next;
    }

    g_staging.clear();
    file = target->files;
    while (file != nullptr) {
        FileEntry entry = file->data;
        std::error_code sizeError;
        long long currentSize = static_cast<long long>(fs::file_size(entry.name, sizeError));
        if (!sizeError) entry.size = currentSize;
        g_staging.enqueue(entry);
        file = file->next;
    }

    g_headCommit = target->id;
    g_undo.clear();
    for (const fs::directory_entry& item : fs::directory_iterator(".minigit")) {
        if (item.path().filename().string().compare(0, 12, "undo_commit_") == 0) {
            std::error_code ec;
            fs::remove(item.path(), ec);
        }
    }

    if (isHeadDetached()) {
        std::cout << "HEAD is now at commit " << target->id << " (detached HEAD): "
                  << target->message << "\n";
    } else {
        std::cout << "HEAD is now at commit " << target->id << " on branch " << g_currentBranch
                  << ": " << target->message << "\n";
    }
    return 0;
}
