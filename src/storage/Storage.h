#pragma once
#include <string>
#include "../core/Queue.h"
#include "../core/Stack.h"
#include "../core/Types.h"

bool parseNumber(const std::string& text, long long& out);

bool saveQueue(const Queue<FileEntry>& q, const std::string& path);
void loadQueue(Queue<FileEntry>& q, const std::string& path);

bool saveStash(const Stack<StashRecord>& s, const std::string& path);
void loadStash(Stack<StashRecord>& s, const std::string& path);

bool saveUndo(const Stack<UndoRecord>& s, const std::string& path);
void loadUndo(Stack<UndoRecord>& s, const std::string& path);

void loadAll();
bool saveAll();
