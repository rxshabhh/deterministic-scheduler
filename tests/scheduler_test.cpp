#include "il/scheduler.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <thread>
#include <vector>

namespace {

constexpr std::size_t kThreads   = 4;
constexpr std::size_t kTurnsEach = 3;

// Runs the whole thing once and reports the interleaving that resulted.
std::vector<il::ThreadId> runOnce() {
    std::vector<il::ThreadId> order;
    for (std::size_t round = 0; round < kTurnsEach; ++round) {
        for (il::ThreadId id = 0; id < kThreads; ++id) {
            order.push_back(id);
        }
    }

    il::Scheduler scheduler(order);

    // Deliberately unguarded. If the scheduler works, only the token holder
    // ever touches this, and the handover passes through scheduler's mutex,
    // which orders one thread's writes before the next thread's reads. If the
    // scheduler is broken, this is a data race - so running these tests under
    // ThreadSanitizer is a genuine check of the core invariant, not a formality.
    std::vector<il::ThreadId> log;

    {
        std::vector<std::jthread> threads;
        for (il::ThreadId id = 0; id < kThreads; ++id) {
            threads.emplace_back([&scheduler, &log, id] {
                for (std::size_t turn = 0; turn < kTurnsEach; ++turn) {
                    scheduler.waitForTurn(id);
                    log.push_back(id);
                    scheduler.yieldToken();
                }
            });
        }
    }  // jthreads join here

    return log;
}

}  // namespace

TEST(Scheduler, FollowsTheHardcodedOrder) {
    const std::vector<il::ThreadId> expected = {0, 1, 2, 3, 0, 1, 2, 3, 0, 1, 2, 3};
    EXPECT_EQ(runOnce(), expected);
}

TEST(Scheduler, ProducesAnIdenticalInterleavingOnEveryRun) {
    const std::vector<il::ThreadId> first = runOnce();
    for (int run = 1; run < 100; ++run) {
        EXPECT_EQ(runOnce(), first) << "run " << run << " diverged";
    }
}
