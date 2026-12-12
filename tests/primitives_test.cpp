#include "counter_program.h"

#include "il/strategy.h"

#include <gtest/gtest.h>

using il::test::CounterResult;
using il::test::kExpectedTotal;
using il::test::Trace;

namespace {

// The primitives are tested under the fixed round-robin schedule, so every
// expected value below is exact rather than "sometimes".
CounterResult runRoundRobin(bool locked) {
    il::RoundRobinStrategy strategy;
    return il::test::runCounter(strategy, locked);
}

}  // namespace

TEST(Primitives, UnlockedCounterLosesUpdatesUnderRoundRobin) {
    // Round-robin switches threads between every load and store, so both
    // threads read the same value before either writes: half the increments
    // are lost.
    EXPECT_EQ(runRoundRobin(/*locked=*/false).counter, kExpectedTotal / 2);
}

TEST(Primitives, LockedCounterIsCorrect) {
    EXPECT_EQ(runRoundRobin(/*locked=*/true).counter, kExpectedTotal);
}

TEST(Primitives, LockedRunBlocksTheSecondThreadOnTheMutex) {
    // A Lock is logged when attempted, so a Lock by one thread appearing while
    // another holds the mutex means that attempt had to block.
    constexpr il::ThreadId kNobody = il::Scheduler::kNoThread;
    il::ThreadId holder = kNobody;
    bool contended = false;
    for (const auto& [id, kind] : runRoundRobin(/*locked=*/true).trace) {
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
        const CounterResult first = runRoundRobin(locked);
        for (int run = 1; run < 100; ++run) {
            const CounterResult again = runRoundRobin(locked);
            ASSERT_EQ(again.counter, first.counter) << "run " << run << " locked=" << locked;
            ASSERT_EQ(again.trace, first.trace) << "run " << run << " locked=" << locked;
        }
    }
}
