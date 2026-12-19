#pragma once
#include <string>
#include "../core/Queue.h"
#include "../core/Types.h"

void saveQueue(const Queue<FileEntry>& q, const std::string& path);
void loadQueue(Queue<FileEntry>& q, const std::string& path);

void loadAll();
void saveAll();
