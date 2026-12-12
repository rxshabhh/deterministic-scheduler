#pragma once

#include "il/mutex.h"
#include "il/scheduler.h"
#include "il/shared.h"
#include "il/thread.h"

#include <mutex>
#include <utility>
#include <vector>

namespace il::test {

inline constexpr int kIncrementsEach = 2;
inline constexpr int kExpectedTotal  = 2 * kIncrementsEach;

// Who did what, in order. Targets are dropped: they are addresses, which
// legitimately differ between runs.
using Trace = std::vector<std::pair<ThreadId, Operation::Kind>>;

struct CounterResult {
    int   counter;
    Trace trace;
};

// Two threads each increment a shared counter; the test's main thread spawns
// and joins them. One call = one run = one interleaving, chosen by strategy.
inline CounterResult runCounter(Strategy& strategy, bool locked) {
    Scheduler scheduler(strategy);
    shared<int> counter{0};
    mutex m;

    auto increment = [&] {
        for (int i = 0; i < kIncrementsEach; ++i) {
            if (locked) {
                std::lock_guard<mutex> guard(m);
                counter.store(counter.load() + 1);
            } else {
                counter.store(counter.load() + 1);
            }
        }
    };

    int finalValue = 0;
    run(scheduler, [&] {
        thread a(increment);
        thread b(increment);
        a.join();
        b.join();
        finalValue = counter.load();
    });

    Trace trace;
    for (const Operation& op : scheduler.trace()) {
        trace.emplace_back(op.threadId, op.kind);
    }
    return {finalValue, trace};
}

}  // namespace il::test
