include(FetchContent)

# Pinned to an exact tag rather than a branch: an unpinned dependency means the
# build can break because somebody else pushed a commit, which is a poor failure
# mode for a project about reproducibility.
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.15.2
)
FetchContent_MakeAvailable(googletest)

add_executable(il_tests
    scheduler_test.cpp
    primitives_test.cpp
    strategy_test.cpp
    replay_test.cpp
    explorer_test.cpp
)

target_link_libraries(il_tests
    PRIVATE
        GTest::gtest_main
        il_core
        il_warnings
)

include(GoogleTest)
gtest_discover_tests(il_tests)
