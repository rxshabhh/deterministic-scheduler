#include "il/mutex.h"
#include "il/scheduler.h"
#include "il/shared.h"
#include "il/thread.h"

#include <gtest/gtest.h>

#include <mutex>
#include <utility>
#include <vector>

namespace {

constexpr int kIncrementsEach = 2;
constexpr int kExpectedTotal  = 2 * kIncrementsEach;

// Who did what, in order. Targets are dropped: they are addresses, which
// legitimately differ between runs.
using Trace = std::vector<std::pair<il::ThreadId, il::Operation::Kind>>;

struct Result {
    int   counter;
    Trace trace;
};

// Two threads each increment a shared counter; the test's main thread spawns
// and joins them. The schedule is the scheduler's hardcoded round-robin.
Result runCounter(bool locked) {
    il::Scheduler scheduler;
    il::shared<int> counter{0};
    il::mutex m;

    auto increment = [&] {
        for (int i = 0; i < kIncrementsEach; ++i) {
            if (locked) {
                std::lock_guard<il::mutex> guard(m);
                counter.store(counter.load() + 1);
            } else {
                counter.store(counter.load() + 1);
            }
        }
    };

    int finalValue = 0;
    il::run(scheduler, [&] {
        il::thread a(increment);
        il::thread b(increment);
        a.join();
        b.join();
        finalValue = counter.load();
    });

    Trace trace;
    for (const il::Operation& op : scheduler.trace()) {
        trace.emplace_back(op.threadId, op.kind);
    }
    return {finalValue, trace};
}

}  // namespace

TEST(Primitives, UnlockedCounterLosesUpdatesUnderRoundRobin) {
    // Round-robin switches threads between every load and store, so both
    // threads read the same value before either writes: half the increments
    // are lost.
    EXPECT_EQ(runCounter(/*locked=*/false).counter, kExpectedTotal / 2);
}

TEST(Primitives, LockedCounterIsCorrect) {
    EXPECT_EQ(runCounter(/*locked=*/true).counter, kExpectedTotal);
}

TEST(Primitives, LockedRunBlocksTheSecondThreadOnTheMutex) {
    // Proves contention really happened: someone was made to wait in lock()
    // rather than the threads simply taking turns between critical sections.
    // A Lock is logged when attempted, so a Lock by one thread appearing while
    // another holds the mutex means that attempt had to block.
    constexpr il::ThreadId kNobody = il::Scheduler::kNoThread;
    il::ThreadId holder = kNobody;
    bool contended = false;
    for (const auto& [id, kind] : runCounter(/*locked=*/true).trace) {
        if (kind == il::Operation::Kind::Lock) {
            if (holder == kNobody) holder = id;
            else if (holder != id) contended = true;
        } else if (kind == il::Operation::Kind::Unlock) {
            holder = kNobody;
        }
    }
    EXPECT_TRUE(contended);
}

TEST(Primitives, IdenticalTraceOnEveryRun) {
    for (bool locked : {false, true}) {
        const Result first = runCounter(locked);
        for (int run = 1; run < 100; ++run) {
            const Result again = runCounter(locked);
            ASSERT_EQ(again.counter, first.counter) << "run " << run << " locked=" << locked;
            ASSERT_EQ(again.trace, first.trace) << "run " << run << " locked=" << locked;
        }
    }
}
