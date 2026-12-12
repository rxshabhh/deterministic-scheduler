#include "il/scheduler.h"
#include "il/strategy.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <thread>
#include <vector>

namespace {

constexpr std::size_t kThreads   = 4;
constexpr std::size_t kTurnsEach = 3;

// Runs the whole thing once and reports the interleaving that resulted.
std::vector<il::ThreadId> runOnce() {
    il::RoundRobinStrategy strategy;
    il::Scheduler scheduler(strategy);

    // registration order is what fixes the round-robin schedule.
    std::vector<il::ThreadId> ids;
    for (std::size_t i = 0; i < kThreads; ++i) {
        ids.push_back(scheduler.registerThread());
    }

    std::vector<il::ThreadId> log;

    {
        std::vector<std::jthread> threads;
        for (il::ThreadId id : ids) {
            threads.emplace_back([&scheduler, &log, id] {
                for (std::size_t turn = 0; turn < kTurnsEach; ++turn) {
                    scheduler.waitForTurn(id);
                    log.push_back(id);
               
                    if (turn + 1 == kTurnsEach) scheduler.finish(id);
                    else scheduler.yield(id);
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
