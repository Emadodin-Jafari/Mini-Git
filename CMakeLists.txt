cmake_minimum_required(VERSION 3.20)
project(Mini_Git)

set(CMAKE_CXX_STANDARD 17)

add_executable(Mini_Git
        main.cpp
        src/commands/Init.cpp
        src/commands/AddStatus.cpp
        src/commands/Stubs.cpp
        src/commands/Commands.h
        src/core/Types.h
        src/core/Queue.h
        src/core/Stack.h
)
