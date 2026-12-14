#pragma once

#include "il/bug.h"
#include "il/operation.h"

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace il {

class Strategy;

struct Exploration {
    std::optional<Bug>    bug;       // empty: no bug within the runs tried
    std::vector<ThreadId> schedule;  // the failing run's choices, for ReplayStrategy
    std::size_t           runs = 0;  // how many runs it took
};

// The outer loop: runs `test` from scratch, once per schedule, until a run
// finds a bug, maxRuns is reached, or the strategy has no more schedules.
//
// `test` is the whole test: it must create all its shared state and threads
// inside itself, so every run starts fresh. To replay a found bug, call this
// again with a ReplayStrategy of the returned schedule and maxRuns = 1.
Exploration explore(Strategy& strategy, std::size_t maxRuns, std::function<void()> test);

// An assertion inside a test. A failing check is reported as a bug for this
// run; the run continues so its schedule is recorded to the end.
void check(bool condition, const std::string& message);

}  // namespace il
