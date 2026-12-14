cmake_minimum_required(VERSION 3.20)
project(interleave CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Warnings are carried by an INTERFACE target rather than CMAKE_CXX_FLAGS.
# FetchContent compiles GoogleTest inside this build, and a global flag would
# apply to its sources too - producing warnings in code we cannot fix.
add_library(il_warnings INTERFACE)
target_compile_options(il_warnings INTERFACE -Wall -Wextra)

find_package(Threads REQUIRED)

add_subdirectory(src)
add_subdirectory(baseline)

enable_testing()
add_subdirectory(tests)
