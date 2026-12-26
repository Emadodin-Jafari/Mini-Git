cmake_minimum_required(VERSION 3.20)
project(Mini_Git)

set(CMAKE_CXX_STANDARD 17)

add_executable(Mini_Git
        main.cpp
        src/commands/Init.cpp
        src/commands/AddStatus.cpp
        src/commands/Stash.cpp
        src/commands/Undo.cpp
        src/commands/Commit.cpp
        src/commands/Branch.cpp
        src/commands/Checkout.cpp
        src/commands/Gc.cpp
        src/commands/Log.cpp
        src/commands/LsFiles.cpp
        src/storage/Storage.cpp
)

add_subdirectory(tests)
