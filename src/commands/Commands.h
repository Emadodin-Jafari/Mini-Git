#pragma once
#include <string>
#include "../core/Queue.h"
#include "../core/Stack.h"
#include "../core/Types.h"
#include "../core/CommitList.h"
#include "../core/Branch.h"

extern Queue<FileEntry> g_staging;
extern Stack<StashRecord> g_stash;
extern Stack<UndoRecord> g_undo;
extern CommitList g_commits;
extern BranchList g_branches;
extern std::string g_currentBranch;
extern int g_headCommit;

bool isRepoInitialized();

int cmdInit();
int cmdAdd(const std::string& filename);
int cmdStatus();

int cmdStash();
int cmdStashPop();
bool restoreStash(int id);
bool restoreUndoneStash(int id);
bool restoreOverwritten(int id);
bool stashCounts(int id, int& total, int& staged);

int cmdUndo();

int cmdCommit(const std::string& msg);
int cmdBranch(const std::string& name);
int cmdCheckout(const std::string& id);
int cmdLog(const std::string& option);
int cmdLsFiles(const std::string& option);
int cmdGc();

void normalizeHead();
void recordHeadCommit(int id);
bool isHeadDetached();
