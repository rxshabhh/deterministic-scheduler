# Deliberately does not link il_core: the baseline is what you get without it.
add_executable(il_baseline unlocked_counter.cpp)
target_link_libraries(il_baseline PRIVATE Threads::Threads il_warnings)
