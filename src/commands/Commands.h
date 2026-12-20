#pragma once
#include <string>
#include "../core/Queue.h"
#include "../core/Stack.h"
#include "../core/Types.h"

extern Queue<FileEntry> g_staging;
extern Stack<StashRecord> g_stash;
extern Stack<UndoRecord> g_undo;

bool isRepoInitialized();

int cmdInit();
int cmdAdd(const std::string& filename);
int cmdStatus();

int cmdStash();
int cmdStashPop();
bool restoreStash(int id);
bool restoreOverwritten(int id);

int cmdUndo();

int cmdCommit(const std::string& msg, FileEntry* files, int n);
int cmdBranch(const std::string& name);
int cmdCheckout(const std::string& id);
int cmdLog(const std::string& option);
int cmdLsFiles(const std::string& option);
int cmdGc();
