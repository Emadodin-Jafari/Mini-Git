#include <iostream>
#include "Commands.h"

BranchList g_branches;
std::string g_currentBranch;
int g_headCommit = 0;

static bool isValidBranchName(const std::string& name) {
    if (name.empty()) return false;
    for (size_t i = 0; i < name.size(); ++i) {
        char c = name[i];
        if (c == '|' || c == '\n' || c == '\r' || c == ' ' || c == '\t') return false;
    }
    return true;
}

void normalizeHead() {
    if (g_branches.isEmpty()) {
        g_branches.append(new BranchNode("master", 0));
    }
    if (g_currentBranch.empty() || g_branches.find(g_currentBranch) == nullptr) {
        BranchNode* first = g_branches.head();
        g_currentBranch = first->name;
        g_headCommit = first->commitId;
    }
}

void recordHeadCommit(int id) { //updating commit id
    BranchNode* branch = g_branches.find(g_currentBranch);
    bool attached = (branch != nullptr && branch->commitId == g_headCommit);
    g_headCommit = id;
    if (attached) branch->commitId = id;
}

bool isHeadDetached() { //It checks whether the HEAD points to a commit rather than a branch.
    BranchNode* branch = g_branches.find(g_currentBranch);
    if (branch == nullptr) return true;
    return branch->commitId != g_headCommit;
}

static void sortNames(std::string* names, int count) { //sorting files name by insertion sort
    for (int i = 1; i < count; ++i) {
        std::string key = names[i];
        int j = i - 1;
        while (j >= 0 && names[j] > key) {
            names[j + 1] = names[j];
            --j;
        }
        names[j + 1] = key;
    }
}

static int listBranches() { //show all branches
    int count = g_branches.size();
    std::string* names = new std::string[count];
    int filled = 0;
    BranchList::Iterator it = g_branches.iterator();
    while (it.hasNext()) {
        names[filled++] = it.next()->name;
    }
    sortNames(names, count);
    bool detached = isHeadDetached();
    for (int i = 0; i < count; ++i) {
        BranchNode* branch = g_branches.find(names[i]);
        bool current = !detached && branch->name == g_currentBranch;
        std::cout << (current ? "* " : "  ") << branch->name << '\n';
    }
    if (detached) {
        std::cout << "HEAD detached at commit " << g_headCommit << '\n';
    }
    delete[] names;
    return 0;
}

int cmdBranch(const std::string& name) { //making a branch
    if (name.empty()) return listBranches();
    if (!isValidBranchName(name)) {
        std::cout << "Error: branch name must not be empty or contain '|' or spaces.\n";
        return 1;
    }
    if (g_branches.find(name) != nullptr) {
        std::cout << "Error: branch already exists: " << name << "\n";
        return 1;
    }
    g_branches.append(new BranchNode(name, g_headCommit));

    UndoRecord undo;
    undo.type = "branch";
    undo.name = name;
    undo.id = g_headCommit;
    g_undo.push(undo);

    std::cout << "Created branch " << name << " at commit " << g_headCommit << "\n";
    return 0;
}
