#include <iostream>
#include <string>
#include "src/commands/Commands.h"
#include "src/storage/Storage.h"

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Usage: minigit <command> [arguments]\n";
        return 1;
    }

    std::string cmd = argv[1];

    if (cmd == "init") {
        if (argc != 2) {
            std::cout << "Usage: minigit init\n";
            return 1;
        }
        return cmdInit();
    }

    if (!isRepoInitialized()) {
        std::cout << "Error: this folder is not a Mini-Git repository. Run 'minigit init' first.\n";
        return 1;
    }

    loadAll();
    int code = 0;

    if (cmd == "add") {
        if (argc != 3) {
            std::cout << "Usage: minigit add <filename>\n";
            code = 1;
        } else {
            code = cmdAdd(argv[2]);
        }
    } else if (cmd == "status") {
        if (argc != 2) {
            std::cout << "Usage: minigit status\n";
            code = 1;
        } else {
            code = cmdStatus();
        }
    } else if (cmd == "stash") {
        if (argc == 2) {
            code = cmdStash();
        } else if (argc == 3 && std::string(argv[2]) == "pop") {
            code = cmdStashPop();
        } else {
            std::cout << "Usage: minigit stash [pop]\n";
            code = 1;
        }
    } else if (cmd == "undo") {
        if (argc != 2) {
            std::cout << "Usage: minigit undo\n";
            code = 1;
        } else {
            code = cmdUndo();
        }
    } else if (cmd == "commit") {
        if (argc != 4 || std::string(argv[2]) != "-m") {
            std::cout << "Usage: minigit commit -m \"message\"\n";
            code = 1;
        } else {
            code = cmdCommit(argv[3], nullptr, 0);
        }
    } else if (cmd == "branch") {
        if (argc == 2) {
            code = cmdBranch("");
        } else if (argc == 3) {
            code = cmdBranch(argv[2]);
        } else {
            std::cout << "Usage: minigit branch [name]\n";
            code = 1;
        }
    } else if (cmd == "checkout") {
        if (argc != 3) {
            std::cout << "Usage: minigit checkout <commit_id>\n";
            code = 1;
        } else {
            code = cmdCheckout(argv[2]);
        }
    } else if (cmd == "log") {
        if (argc != 3 || std::string(argv[2]) != "--date-order") {
            std::cout << "Usage: minigit log --date-order\n";
            code = 1;
        } else {
            code = cmdLog(argv[2]);
        }
    } else if (cmd == "ls-files") {
        if (argc != 3 || std::string(argv[2]) != "--sort=size") {
            std::cout << "Usage: minigit ls-files --sort=size\n";
            code = 1;
        } else {
            code = cmdLsFiles(argv[2]);
        }
    } else if (cmd == "gc") {
        if (argc != 2) {
            std::cout << "Usage: minigit gc\n";
            code = 1;
        } else {
            code = cmdGc();
        }
    } else {
        std::cout << "Error: unknown command: " << cmd << "\n";
        code = 1;
    }

    if (!saveAll()) {
        std::cout << "Error: could not save Mini-Git data.\n";
        if (code == 0) code = 1;
    }
    return code;
}
