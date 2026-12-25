#pragma once
#include <string>
#include "Types.h"

struct CommitFileNode {
    FileEntry data;
    CommitFileNode* next;
    explicit CommitFileNode(const FileEntry& value) : data(value), next(nullptr) {}
};

struct CommitNode {
    int id = 0;
    std::string message;
    long long timestamp = 0;
    CommitFileNode* files = nullptr;
    int fileCount = 0;
    CommitNode* parent = nullptr;
    CommitNode* next = nullptr;

    CommitNode() = default;
    CommitNode(const CommitNode&) = delete;
    CommitNode& operator=(const CommitNode&) = delete;
    ~CommitNode() { clearFiles(); }

    void addFile(const FileEntry& entry) { //add a file to the end of the commit file list
        CommitFileNode* node = new CommitFileNode(entry);
        if (files == nullptr) {
            files = node;
        } else {
            CommitFileNode* cur = files;
            while (cur->next != nullptr) {
                cur = cur->next;
            }
            cur->next = node;
        }
        ++fileCount;
    }

    void clearFiles() { //delete all file nodes of this commit
        while (files != nullptr) {
            CommitFileNode* old = files;
            files = old->next;
            delete old;
        }
        fileCount = 0;
    }
};
