#pragma once
#include <string>
#include "../core/Queue.h"
#include "../core/Stack.h"
#include "../core/Types.h"
#include "../core/CommitList.h"
#include "../core/Branch.h"

bool parseNumber(const std::string& text, long long& out);

bool saveQueue(const Queue<FileEntry>& q, const std::string& path);
void loadQueue(Queue<FileEntry>& q, const std::string& path);

bool saveStash(const Stack<StashRecord>& s, const std::string& path);
void loadStash(Stack<StashRecord>& s, const std::string& path);

bool saveUndo(const Stack<UndoRecord>& s, const std::string& path);
void loadUndo(Stack<UndoRecord>& s, const std::string& path);

bool saveCommits(const CommitList& list, const std::string& path);
void loadCommits(CommitList& list, const std::string& path);

bool saveBranches(const BranchList& list, const std::string& path);
void loadBranches(BranchList& list, const std::string& path);

bool saveHead(const std::string& path);
void loadHead(const std::string& path);

void loadAll();
bool saveAll();
