#include <iostream>
#include "Commands.h"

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
        if (!restoreStash(record.id)) {
            std::cout << "Error: stash files are missing for id " << record.id << ".\n";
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
            std::cout << "Error: stash files are missing for id " << record.id << ".\n";
            return 1;
        }
        FileEntry removed;
        for (int i = 0; i < record.count; ++i) {
            g_staging.removeLast(removed);
        }
        StashRecord restored;
        restored.id = record.id;
        restored.count = record.count;
        g_stash.push(restored);
        g_undo.pop(record);
        std::cout << "Undid stash pop " << record.id << "\n";
        return 0;
    }

    std::cout << "Error: unknown undo record.\n";
    return 1;
}
