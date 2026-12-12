#include "counter_program.h"

#include "il/strategy.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <set>

using il::test::CounterResult;
using il::test::kExpectedTotal;
using il::test::Trace;

namespace {

constexpr std::uint64_t kSeeds = 50;

CounterResult runRandom(std::uint64_t seed, bool locked) {
    il::RandomStrategy strategy(seed);
    return il::test::runCounter(strategy, locked);
}

}  // namespace

TEST(RoundRobinStrategy, PicksTheNextEnabledThreadAndWraps) {
    il::RoundRobinStrategy rr;          // thread 0 holds the token first
    EXPECT_EQ(rr.pick({0, 1, 2}), 1u);
    EXPECT_EQ(rr.pick({0, 2}), 2u);     // 1 is blocked: skipped
    EXPECT_EQ(rr.pick({0, 1, 2}), 0u);  // wraps past the end
    EXPECT_FALSE(rr.hasMoreSchedules());
}

TEST(RandomStrategy, OnlyEverPicksAnEnabledThread) {
    il::RandomStrategy random(7);
    const std::vector<il::ThreadId> enabled = {2, 5, 9};
    for (int i = 0; i < 1000; ++i) {
        const il::ThreadId picked = random.pick(enabled);
        EXPECT_TRUE(picked == 2 || picked == 5 || picked == 9) << picked;
    }
    EXPECT_TRUE(random.hasMoreSchedules());
}

TEST(RandomStrategy, SameSeedGivesTheSameInterleaving) {
    for (std::uint64_t seed = 0; seed < kSeeds; ++seed) {
        const CounterResult first = runRandom(seed, /*locked=*/false);
        for (int run = 1; run < 10; ++run) {
            ASSERT_EQ(runRandom(seed, /*locked=*/false).trace, first.trace) << "seed " << seed;
        }
    }
}

TEST(RandomStrategy, DifferentSeedsGiveDifferentInterleavings) {
    std::set<Trace> distinct;
    for (std::uint64_t seed = 0; seed < kSeeds; ++seed) {
        distinct.insert(runRandom(seed, /*locked=*/false).trace);
    }
    // Not "all different": two seeds may legitimately land on one schedule.
    EXPECT_GT(distinct.size(), kSeeds / 2);
}

TEST(RandomStrategy, FindsTheLostUpdateOnSomeSeedsButNotAll) {
    // The point of exploring: the bug depends on the interleaving, so some
    // schedules expose it and others hide it.
    int buggy = 0;
    int correct = 0;
    for (std::uint64_t seed = 0; seed < kSeeds; ++seed) {
        if (runRandom(seed, /*locked=*/false).counter == kExpectedTotal) ++correct;
        else ++buggy;
    }
    EXPECT_GT(buggy, 0);
    EXPECT_GT(correct, 0);
}

TEST(RandomStrategy, LockedCounterIsCorrectUnderEverySeed) {
    for (std::uint64_t seed = 0; seed < kSeeds; ++seed) {
        EXPECT_EQ(runRandom(seed, /*locked=*/true).counter, kExpectedTotal) << "seed " << seed;
    }
}
