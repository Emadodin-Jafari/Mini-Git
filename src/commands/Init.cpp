#include <filesystem>
#include <fstream>
#include <iostream>
#include "Commands.h"

namespace fs = std::filesystem;

bool isRepoInitialized() {
    return fs::exists(".minigit") && fs::is_directory(".minigit");
}

int cmdInit() {
    if (fs::exists(".minigit")) {
        std::cout << "Warning: Mini-Git repository already exists in this folder.\n";
        return 1;
    }
    fs::create_directories(".minigit/objects");
    fs::create_directories(".minigit/stash");
    std::ofstream staging(".minigit/staging.txt");
    std::ofstream stash(".minigit/stash.txt");
    std::ofstream undo(".minigit/undo.txt");
    std::ofstream commits(".minigit/commits.txt");
    std::ofstream branches(".minigit/branches.txt");
    branches << "B|master|0\n";
    std::ofstream head(".minigit/head.txt");
    head << "master|0\n";
    std::cout << "Initialized empty Mini-Git repository in .minigit\n";
    return 0;
}
