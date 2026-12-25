#include <iostream>
#include "Commands.h"

static void mergeByName(FileEntry* items, FileEntry* temp, int left, int right) { //merge sort by name, ascending
    if (right - left < 2) return;
    int mid = left + (right - left) / 2;
    mergeByName(items, temp, left, mid);
    mergeByName(items, temp, mid, right);
    int i = left;
    int j = mid;
    int k = left;
    while (i < mid && j < right) {
        if (items[j].name < items[i].name) {
            temp[k++] = items[j++];
        } else {
            temp[k++] = items[i++];
        }
    }
    while (i < mid) temp[k++] = items[i++];
    while (j < right) temp[k++] = items[j++];
    for (int x = left; x < right; ++x) items[x] = temp[x];
}

static void radixSortBySizeDesc(FileEntry* items, FileEntry* temp, int count, long long maxSize) { //stable LSD radix sort on size
    const int BASE = 256;
    const int PASSES = 8; //sizes are 64-bit keys
    for (int pass = 0; pass < PASSES; ++pass) {
        int shift = pass * 8;
        size_t counts[BASE] = {0};
        for (int i = 0; i < count; ++i) {
            //larger sizes get smaller keys, so ascending order gives larger sizes first
            unsigned long long key = static_cast<unsigned long long>(maxSize - items[i].size);
            counts[(key >> shift) & 0xFF]++;
        }
        size_t next[BASE];
        size_t total = 0;
        for (int b = 0; b < BASE; ++b) {
            next[b] = total;
            total += counts[b];
        }
        for (int i = 0; i < count; ++i) {
            unsigned long long key = static_cast<unsigned long long>(maxSize - items[i].size);
            int bucket = static_cast<int>((key >> shift) & 0xFF);
            temp[next[bucket]++] = items[i];
        }
        for (int i = 0; i < count; ++i) items[i] = temp[i];
    }
}

int cmdLsFiles(const std::string& option) {
    if (option != "--sort=size") {
        std::cout << "Usage: minigit ls-files --sort=size\n";
        return 1;
    }
    CommitNode* latest = g_commits.tail();
    if (latest == nullptr) {
        std::cout << "No commits yet.\n";
        return 0;
    }

    int count = 0;
    CommitFileNode* file = latest->files;
    while (file != nullptr) {
        ++count;
        file = file->next;
    }
    if (count == 0) {
        std::cout << "No files tracked in commit " << latest->id << ".\n";
        return 0;
    }

    FileEntry* items = new FileEntry[count];
    FileEntry* temp = new FileEntry[count];
    long long maxSize = 0;
    int filled = 0;
    file = latest->files;
    while (file != nullptr) {
        items[filled] = file->data;
        if (filled == 0 || items[filled].size > maxSize) maxSize = items[filled].size;
        ++filled;
        file = file->next;
    }

    mergeByName(items, temp, 0, filled); //equal sizes must keep their name order
    radixSortBySizeDesc(items, temp, filled, maxSize);

    for (int i = 0; i < filled; ++i) {
        std::cout << items[i].size << " " << items[i].name << '\n';
    }

    delete[] temp;
    delete[] items;
    return 0;
}
