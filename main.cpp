#include <iostream>
#include <string>
#include "src/commands/Commands.h"

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Usage: minigit <command> [arguments]\n";
        return 1;
    }

    std::string cmd = argv[1];
    if (cmd == "init") return cmdInit();

    if (!isRepoInitialized()) {
        std::cout << "Error: this folder is not a Mini-Git repository. Run 'minigit init' first.\n";
        return 1;
    }

    if (cmd == "add") {
        if (argc < 3) {
            std::cout << "Usage: minigit add <filename>\n";
            return 1;
        }
        return cmdAdd(argv[2]);
    }
    if (cmd == "status") return cmdStatus();
    if (cmd == "commit") {
        if (argc >= 4 && std::string(argv[2]) == "-m") {
            return cmdCommit(argv[3], nullptr, 0);
        }
        std::cout << "Usage: minigit commit -m \"message\"\n";
        return 1;
    }
    if (cmd == "branch") {
        if (argc < 3) {
            std::cout << "Usage: minigit branch <name>\n";
            return 1;
        }
        return cmdBranch(argv[2]);
    }
    if (cmd == "checkout") {
        if (argc < 3) {
            std::cout << "Usage: minigit checkout <commit_id>\n";
            return 1;
        }
        return cmdCheckout(argv[2]);
    }
    if (cmd == "log") {
        if (argc < 3) {
            std::cout << "Usage: minigit log --date-order\n";
            return 1;
        }
        return cmdLog(argv[2]);
    }
    if (cmd == "ls-files") {
        if (argc < 3) {
            std::cout << "Usage: minigit ls-files --sort=size\n";
            return 1;
        }
        return cmdLsFiles(argv[2]);
    }
    if (cmd == "gc") return cmdGc();

    std::cout << "Error: unknown command: " << cmd << "\n";
    return 1;
}
