#include <filesystem>
#include <iostream>
#include "Commands.h"
#include "../storage/Storage.h"

namespace fs = std::filesystem;

Stack<UndoRecord> g_undo;

static bool lastStagedIs(const std::string& name) {
    Queue<FileEntry>::Iterator it = g_staging.iterator();
    bool found = false;
    std::string last;
    while (it.hasNext()) {
        last = it.next().name;
        found = true;
    }
    return found && last == name;
}

int cmdUndo() {
    UndoRecord record;
    if (!g_undo.top(record)) {
        std::cout << "Error: nothing to undo.\n";
        return 1;
    }

    if (record.type == "add") {
        if (!lastStagedIs(record.name)) {
            std::cout << "Error: undo history does not match the staging area.\n";
            return 1;
        }
        FileEntry entry;
        g_staging.removeLast(entry);
        g_undo.pop(record);
        std::cout << "Undid add: " << record.name << "\n";
        return 0;
    }

    if (record.type == "stash") {
        StashRecord top;
        if (!g_stash.top(top) || top.id != record.id) {
            std::cout << "Error: undo history does not match the stash stack.\n";
            return 1;
        }
        if (!restoreUndoneStash(record.id)) {
            return 1;
        }
        g_stash.pop(top);
        g_undo.pop(record);
        std::cout << "Undid stash " << record.id << "\n";
        return 0;
    }

    if (record.type == "stash-pop") {
        if (g_staging.size() < record.count) {
            std::cout << "Error: undo history does not match the staging area.\n";
            return 1;
        }
        if (!restoreOverwritten(record.id)) {
            return 1;
        }
        FileEntry removed;
        for (int i = 0; i < record.count; ++i) {
            g_staging.removeLast(removed);
        }
        int total = 0;
        int staged = 0;
        if (!stashCounts(record.id, total, staged)) {
            total = record.count;
            staged = record.count;
        }
        StashRecord restored;
        restored.id = record.id;
        restored.count = total;
        restored.stagedCount = staged;
        g_stash.push(restored);
        g_undo.pop(record);
        std::cout << "Undid stash pop " << record.id << "\n";
        return 0;
    }

    if (record.type == "commit") {
        CommitNode* commit = g_commits.find(record.id);
        if (commit == nullptr) {
            std::cout << "Error: undo history does not match the commit history.\n";
            return 1;
        }
        if (record.name.empty() || !fs::exists(record.name)) {
            std::cout << "Error: missing staging snapshot for commit " << record.id << ".\n";
            return 1;
        }
        int parentId = (commit->parent != nullptr) ? commit->parent->id : 0;
        loadQueue(g_staging, record.name);
        if (g_staging.isEmpty()) {
            std::cout << "Error: undo history does not match the staging area.\n";
            return 1;
        }
        g_commits.remove(record.id);
        recordHeadCommit(parentId);
        g_undo.pop(record);
        std::error_code ec;
        fs::remove(record.name, ec);
        std::cout << "Undid commit " << record.id << "\n";
        return 0;
    }

    if (record.type == "branch") {
        if (g_branches.find(record.name) == nullptr) {
            std::cout << "Error: undo history does not match the branch list.\n";
            return 1;
        }
        if (record.name == g_currentBranch) {
            std::cout << "Error: undo history does not match the branch list.\n";
            return 1;
        }
        g_branches.remove(record.name);
        g_undo.pop(record);
        std::cout << "Undid branch: " << record.name << "\n";
        return 0;
    }

    std::cout << "Error: unknown undo record.\n";
    return 1;
}
