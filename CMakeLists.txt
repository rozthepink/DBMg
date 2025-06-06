cmake_minimum_required(VERSION 3.26)
project(DBMg)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
        fmt
        GIT_REPOSITORY  https://github.com/fmtlib/fmt
        GIT_TAG         11.0.2
)

FetchContent_MakeAvailable(fmt)

add_executable(DBMg
        main.cpp
        commands.cpp
        database.cpp
        commands.cpp
        commands.h
)
target_link_libraries(DBMg fmt)