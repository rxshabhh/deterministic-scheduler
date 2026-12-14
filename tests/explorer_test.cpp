#include "il/explorer.h"
#include "il/mutex.h"
#include "il/shared.h"
#include "il/strategy.h"
#include "il/thread.h"

#include <gtest/gtest.h>

#include <chrono>
#include <cstddef>
#include <functional>
#include <iostream>
#include <mutex>
#include <utility>

namespace {

constexpr std::size_t kMaxRuns = 1000;

// The test body owns all its state, so every run starts from scratch.
void counterTest(bool locked) {
    il::shared<int> counter{0};
    il::mutex m;
    auto increment = [&] {
        for (int i = 0; i < 2; ++i) {
            if (locked) {
                std::lock_guard<il::mutex> guard(m);
                counter.store(counter.load() + 1);
            } else {
                counter.store(counter.load() + 1);
            }
        }
    };
    il::thread a(increment);
    il::thread b(increment);
    a.join();
    b.join();
    il::check(counter.load() == 4, "lost update: counter != 4");
}

// The textbook deadlock: each thread takes the two locks in opposite order.
void twoMutexTest() {
    il::mutex first;
    il::mutex second;
    il::thread a([&] {
        std::lock_guard<il::mutex> g1(first);
        std::lock_guard<il::mutex> g2(second);
    });
    il::thread b([&] {
        std::lock_guard<il::mutex> g2(second);
        std::lock_guard<il::mutex> g1(first);
    });
    a.join();
    b.join();
}

il::Exploration replay(const il::Exploration& found, std::function<void()> test) {
    il::ReplayStrategy strategy(found.schedule);
    return il::explore(strategy, 1, std::move(test));
}

}  // namespace

TEST(Explorer, FindsTheLostUpdate) {
    il::RandomStrategy random(1);
    const auto start = std::chrono::steady_clock::now();
    const il::Exploration found = il::explore(random, kMaxRuns, [] { counterTest(false); });
    const auto elapsed = std::chrono::steady_clock::now() - start;

    ASSERT_TRUE(found.bug.has_value());
    EXPECT_EQ(found.bug->kind, il::Bug::Kind::AssertionFailure);
    EXPECT_FALSE(found.schedule.empty());
    std::cout << "  lost update found after " << found.runs << " run(s) in "
              << std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count()
              << " us\n";
}

TEST(Explorer, FoundLostUpdateReplaysToTheSameBug) {
    il::RandomStrategy random(1);
    const il::Exploration found = il::explore(random, kMaxRuns, [] { counterTest(false); });
    ASSERT_TRUE(found.bug.has_value());

    for (int i = 0; i < 20; ++i) {
        const il::Exploration again = replay(found, [] { counterTest(false); });
        ASSERT_TRUE(again.bug.has_value()) << "replay " << i;
        EXPECT_EQ(again.bug->message, found.bug->message);
        EXPECT_EQ(again.schedule, found.schedule);
    }
}

TEST(Explorer, CorrectProgramUsesTheWholeBudgetWithoutABug) {
    il::RandomStrategy random(1);
    const il::Exploration result = il::explore(random, 200, [] { counterTest(true); });
    EXPECT_FALSE(result.bug.has_value()) << result.bug->message;
    EXPECT_EQ(result.runs, 200u);
}

TEST(Explorer, StopsAfterOneRunWhenTheStrategyHasNoMoreSchedules) {
    il::RoundRobinStrategy roundRobin;
    const il::Exploration result = il::explore(roundRobin, kMaxRuns, [] { counterTest(true); });
    EXPECT_EQ(result.runs, 1u);
}

TEST(Explorer, FindsTheTwoMutexDeadlock) {
    il::RandomStrategy random(1);
    const auto start = std::chrono::steady_clock::now();
    const il::Exploration found = il::explore(random, kMaxRuns, twoMutexTest);
    const auto elapsed = std::chrono::steady_clock::now() - start;

    ASSERT_TRUE(found.bug.has_value());
    EXPECT_EQ(found.bug->kind, il::Bug::Kind::Deadlock);
    std::cout << "  deadlock found after " << found.runs << " run(s) in "
              << std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count()
              << " us: " << found.bug->message << "\n";
}

TEST(Explorer, FoundDeadlockReplaysToTheSameDeadlock) {
    il::RandomStrategy random(1);
    const il::Exploration found = il::explore(random, kMaxRuns, twoMutexTest);
    ASSERT_TRUE(found.bug.has_value());

    const il::Exploration again = replay(found, twoMutexTest);
    ASSERT_TRUE(again.bug.has_value());
    EXPECT_EQ(again.bug->kind, il::Bug::Kind::Deadlock);
    EXPECT_EQ(again.bug->message, found.bug->message);
}
