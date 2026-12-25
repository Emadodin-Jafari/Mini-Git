#include <iostream>
#include "Commands.h"

static int indexOf(CommitNode** nodes, int count, CommitNode* node) {
    for (int i = 0; i < count; ++i) {
        if (nodes[i] == node) return i;
    }
    return -1;
}

int cmdGc() {
    int count = g_commits.size();
    if (count == 0) {
        std::cout << "Nothing to clean up. There are no commits.\n";
        return 0;
    }

    CommitNode** nodes = new CommitNode*[count];
    bool* reachable = new bool[count];
    int filled = 0;
    CommitList::Iterator it = g_commits.iterator();
    while (it.hasNext()) {
        nodes[filled] = it.next();
        reachable[filled] = false;
        ++filled;
    }

    BranchList::Iterator branchIt = g_branches.iterator();
    while (branchIt.hasNext()) {
        int id = branchIt.next()->commitId;
        while (id > 0) {
            CommitNode* node = g_commits.find(id);
            if (node == nullptr) break;
            int index = indexOf(nodes, filled, node);
            if (index >= 0) reachable[index] = true;
            id = (node->parent != nullptr) ? node->parent->id : 0;
        }
    }

    int headId = g_headCommit;
    while (headId > 0) {
        CommitNode* node = g_commits.find(headId);
        if (node == nullptr) break;
        int index = indexOf(nodes, filled, node);
        if (index >= 0) reachable[index] = true;
        headId = (node->parent != nullptr) ? node->parent->id : 0;
    }

    int removed = 0;
    int kept = 0;
    for (int i = 0; i < filled; ++i) {
        if (reachable[i]) {
            ++kept;
            continue;
        }
        if (g_commits.remove(nodes[i]->id)) ++removed;
    }

    delete[] nodes;
    delete[] reachable;

    if (g_headCommit != 0 && g_commits.find(g_headCommit) == nullptr) {
        BranchNode* branch = g_branches.find(g_currentBranch);
        g_headCommit = (branch != nullptr) ? branch->commitId : 0;
    }

    if (removed == 0) {
        std::cout << "No unreachable commits to remove. All " << kept << " commit(s) are reachable.\n";
    } else {
        std::cout << "Removed " << removed << " unreachable commit(s). " << kept << " commit(s) remain.\n";
    }
    return 0;
}
