#include <climits>
#include <filesystem>
#include <fstream>
#include <iostream>
#include "Commands.h"
#include "../storage/Storage.h"

namespace fs = std::filesystem;

static bool hasFile(const CommitNode* commit, const std::string& name) { //check if a commit tracks a file
    CommitFileNode* file = commit->files;
    while (file != nullptr) {
        if (file->data.name == name) return true;
        file = file->next;
    }
    return false;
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

    int createdEmpty = 0;
    CommitFileNode* file = target->files;
    while (file != nullptr) {
        if (!fs::exists(file->data.name)) {
            std::ofstream create(file->data.name);
            if (!create) {
                std::cout << "Error: could not create file: " << file->data.name << "\n";
                return 1;
            }
            ++createdEmpty;
        }
        file = file->next;
    }

    g_staging.clear(); //staging now matches the files of the target commit
    file = target->files;
    while (file != nullptr) {
        FileEntry entry = file->data;
        std::error_code sizeError;
        long long currentSize = static_cast<long long>(fs::file_size(entry.name, sizeError));
        if (!sizeError) entry.size = currentSize;
        g_staging.enqueue(entry);
        file = file->next;
    }

    recordHeadCommit(target->id);

    std::cout << "HEAD is now at commit " << target->id << " on branch " << g_currentBranch
              << ": " << target->message << "\n";
    if (createdEmpty > 0) {
        std::cout << "Note: file contents are not stored, so " << createdEmpty
                  << " missing file(s) were created empty.\n";
    }
    if (previous != nullptr) {
        CommitFileNode* oldFile = previous->files;
        while (oldFile != nullptr) {
            if (!hasFile(target, oldFile->data.name) && fs::exists(oldFile->data.name)) {
                std::cout << "Note: " << oldFile->data.name
                          << " exists but is not part of this commit.\n";
            }
            oldFile = oldFile->next;
        }
    }
    return 0;
}
