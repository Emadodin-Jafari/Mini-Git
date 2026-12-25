#include <ctime>
#include <iostream>
#include "Commands.h"

static bool comesFirst(const CommitNode* a, const CommitNode* b) { //newer commits come first
    if (a->timestamp != b->timestamp) return a->timestamp > b->timestamp;
    return a->id > b->id;
}

static void mergeSort(CommitNode** items, CommitNode** temp, int left, int right) { //merge sort on commit pointers
    if (right - left < 2) return;
    int mid = left + (right - left) / 2;
    mergeSort(items, temp, left, mid);
    mergeSort(items, temp, mid, right);
    int i = left;
    int j = mid;
    int k = left;
    while (i < mid && j < right) {
        if (comesFirst(items[j], items[i])) {
            temp[k++] = items[j++];
        } else {
            temp[k++] = items[i++];
        }
    }
    while (i < mid) temp[k++] = items[i++];
    while (j < right) temp[k++] = items[j++];
    for (int x = left; x < right; ++x) items[x] = temp[x];
}

static void printDate(long long timestamp) {
    std::time_t time = static_cast<std::time_t>(timestamp);
    const std::tm* local = std::localtime(&time);
    if (local == nullptr) {
        std::cout << timestamp;
        return;
    }
    char text[32];
    if (std::strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S", local) == 0) {
        std::cout << timestamp;
        return;
    }
    std::cout << text;
}

int cmdLog(const std::string& option) {
    if (option != "--date-order") {
        std::cout << "Usage: minigit log --date-order\n";
        return 1;
    }
    if (g_commits.isEmpty()) {
        std::cout << "No commits yet.\n";
        return 0;
    }

    int count = g_commits.size();
    CommitNode** ordered = new CommitNode*[count];
    CommitNode** temp = new CommitNode*[count];
    int filled = 0;
    CommitList::Iterator it = g_commits.iterator();
    while (it.hasNext()) {
        ordered[filled++] = it.next();
    }

    mergeSort(ordered, temp, 0, filled);

    for (int i = 0; i < filled; ++i) {
        CommitNode* node = ordered[i];
        long long parentId = (node->parent != nullptr) ? node->parent->id : 0;
        std::cout << "commit " << node->id << '\n';
        std::cout << "Date: ";
        printDate(node->timestamp);
        std::cout << '\n';
        std::cout << "Parent: " << parentId << '\n';
        std::cout << "Message: " << node->message << '\n';
        std::cout << "Files (" << node->fileCount << "):\n";
        CommitFileNode* file = node->files;
        while (file != nullptr) {
            std::cout << "  " << file->data.name << " (" << file->data.size << " bytes)\n";
            file = file->next;
        }
        if (i + 1 < filled) std::cout << '\n';
    }

    delete[] temp;
    delete[] ordered;
    return 0;
}
