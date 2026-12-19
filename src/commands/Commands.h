#pragma once
#include <string>
#include "../core/Queue.h"
#include "../core/Stack.h"
#include "../core/Types.h"

extern Queue<FileEntry> g_staging;
extern Stack<StashRecord> g_stash;

bool isRepoInitialized();

int cmdInit();
int cmdAdd(const std::string& filename);
int cmdStatus();

int cmdStash();
int cmdStashPop();

int cmdCommit(const std::string& msg, FileEntry* files, int n);
int cmdBranch(const std::string& name);
int cmdCheckout(const std::string& id);
int cmdLog(const std::string& option);
int cmdLsFiles(const std::string& option);
int cmdGc();
