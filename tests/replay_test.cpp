#include "counter_program.h"

#include "il/recorder.h"
#include "il/strategy.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

using il::test::CounterResult;
using il::test::kExpectedTotal;

namespace {

constexpr std::uint64_t kSeeds = 50;

// One file per test so tests never read each other's schedules.
std::filesystem::path scheduleFile() {
    const auto* info = ::testing::UnitTest::GetInstance()->current_test_info();
    return std::filesystem::temp_directory_path() /
           (std::string("il_") + info->name() + ".schedule");
}

struct Recording {
    CounterResult result;
    std::vector<il::ThreadId> schedule;
};

Recording recordRandom(std::uint64_t seed, bool locked) {
    il::RandomStrategy random(seed);
    il::Recorder recorder(random);
    CounterResult result = il::test::runCounter(recorder, locked);
    return {result, recorder.choices()};
}

struct Replay {
    CounterResult result;
    bool diverged;
};

Replay replay(std::vector<il::ThreadId> schedule, bool locked) {
    il::ReplayStrategy strategy(std::move(schedule));
    CounterResult result = il::test::runCounter(strategy, locked);
    return {result, strategy.diverged()};
}

}  // namespace

// The Step 4 milestone: record a run, replay it from the file, same trace.
TEST(Replay, RecordedRunReplaysFromFileWithAnIdenticalTrace) {
    for (bool locked : {false, true}) {
        for (std::uint64_t seed = 0; seed < kSeeds; ++seed) {
            const Recording original = recordRandom(seed, locked);
            il::saveSchedule(scheduleFile(), original.schedule);

            const Replay again = replay(il::loadSchedule(scheduleFile()), locked);
            ASSERT_FALSE(again.diverged) << "seed " << seed << " locked=" << locked;
            ASSERT_EQ(again.result.trace, original.result.trace) << "seed " << seed;
            ASSERT_EQ(again.result.counter, original.result.counter) << "seed " << seed;
        }
    }
}

TEST(Replay, AFoundBugReproducesEveryTime) {
    // Find a schedule that loses an update, then show it is no longer luck.
    std::optional<Recording> buggy;
    for (std::uint64_t seed = 0; seed < kSeeds && !buggy; ++seed) {
        Recording r = recordRandom(seed, /*locked=*/false);
        if (r.result.counter != kExpectedTotal) buggy = std::move(r);
    }
    ASSERT_TRUE(buggy.has_value()) << "no seed exposed the lost update";
    il::saveSchedule(scheduleFile(), buggy->schedule);

    for (int run = 0; run < 100; ++run) {
        const Replay again = replay(il::loadSchedule(scheduleFile()), /*locked=*/false);
        ASSERT_FALSE(again.diverged);
        ASSERT_EQ(again.result.counter, buggy->result.counter) << "run " << run;
    }
}

TEST(Replay, FlagsAScheduleThatRunsOut) {
    std::vector<il::ThreadId> schedule = recordRandom(3, /*locked=*/false).schedule;
    schedule.resize(schedule.size() / 2);
    EXPECT_TRUE(replay(schedule, /*locked=*/false).diverged);
}

TEST(Replay, FlagsAScheduleWithLeftoverChoices) {
    std::vector<il::ThreadId> schedule = recordRandom(3, /*locked=*/false).schedule;
    schedule.push_back(0);
    EXPECT_TRUE(replay(schedule, /*locked=*/false).diverged);
}

TEST(Replay, FlagsAChoiceOfAThreadThatIsNotEnabled) {
    std::vector<il::ThreadId> schedule = recordRandom(3, /*locked=*/false).schedule;
    schedule.front() = 99;  // no such thread
    EXPECT_TRUE(replay(schedule, /*locked=*/false).diverged);
}

TEST(ScheduleFile, IsPlainTextOneIdPerLine) {
    il::saveSchedule(scheduleFile(), {1, 2, 0, 2});

    std::ifstream in(scheduleFile());
    std::stringstream text;
    text << in.rdbuf();
    EXPECT_NE(text.str().find("# interleave schedule v1"), std::string::npos);
    EXPECT_NE(text.str().find("\n1\n2\n0\n2\n"), std::string::npos) << text.str();

    EXPECT_EQ(il::loadSchedule(scheduleFile()), (std::vector<il::ThreadId>{1, 2, 0, 2}));
}

TEST(ScheduleFile, SkipsCommentsBlankLinesAndCRLF) {
    std::ofstream(scheduleFile()) << "# hand-edited\r\n\r\n1\r\n# why 0 here\n0\n";
    EXPECT_EQ(il::loadSchedule(scheduleFile()), (std::vector<il::ThreadId>{1, 0}));
}

TEST(ScheduleFile, RejectsALineThatIsNotAThreadId) {
    for (const char* bad : {"1\nabc\n", "1\n12abc\n", "1\n 2\n", "1\n-1\n"}) {
        std::ofstream(scheduleFile()) << bad;
        EXPECT_THROW(il::loadSchedule(scheduleFile()), std::runtime_error) << bad;
    }
}

TEST(ScheduleFile, RejectsAMissingFile) {
    EXPECT_THROW(il::loadSchedule(scheduleFile().string() + ".missing"), std::runtime_error);
}
