# Sources are listed explicitly rather than globbed: CMake cannot notice a newly
# added file under file(GLOB) without a manual re-run, which shows up later as a
# build that works on one machine and fails on another.
add_library(il_core
    scheduler.cpp
    thread.cpp
    mutex.cpp
    recorder.cpp
    explorer.cpp
    strategies/round_robin.cpp
    strategies/random.cpp
    strategies/replay.cpp
)

# PUBLIC include/  - anything linking il_core can say #include "il/scheduler.h"
# PRIVATE src/     - internal headers stay unreachable from outside the library
target_include_directories(il_core
    PUBLIC  ${PROJECT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
)

# Threads is PUBLIC because a consumer spawns threads of its own against this
# library and needs the same link flags. Warnings are PRIVATE because our
# warning settings are nobody else's concern.
target_link_libraries(il_core
    PUBLIC  Threads::Threads
    PRIVATE il_warnings
)
