cmake_minimum_required(VERSION 3.20)
project(interleave CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(il_core src/scheduler.cpp)
target_include_directories(il_core PUBLIC include)
target_compile_options(il_core PRIVATE -Wall -Wextra)

find_package(Threads REQUIRED)
target_link_libraries(il_core PUBLIC Threads::Threads)