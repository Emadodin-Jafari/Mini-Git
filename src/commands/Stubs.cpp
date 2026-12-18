#include <iostream>
#include "Commands.h"

int cmdCommit(const std::string& msg, FileEntry* files, int n) {
    (void)msg;
    (void)files;
    (void)n;
    std::cout << "Error: commit is not implemented yet.\n";
    return 1;
}

int cmdBranch(const std::string& name) {
    (void)name;
    std::cout << "Error: branch is not implemented yet.\n";
    return 1;
}

int cmdCheckout(const std::string& id) {
    (void)id;
    std::cout << "Error: checkout is not implemented yet.\n";
    return 1;
}

int cmdLog(const std::string& option) {
    (void)option;
    std::cout << "Error: log is not implemented yet.\n";
    return 1;
}

int cmdLsFiles(const std::string& option) {
    (void)option;
    std::cout << "Error: ls-files is not implemented yet.\n";
    return 1;
}

int cmdGc() {
    std::cout << "Error: gc is not implemented yet.\n";
    return 1;
}
