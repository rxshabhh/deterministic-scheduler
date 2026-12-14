#include "il/explorer.h"

#include "il/recorder.h"
#include "il/scheduler.h"
#include "il/thread.h"

#include <memory>
#include <thread>
#include <utility>

namespace il {

namespace {

// Everything one run needs, in one allocation, so a deadlocked run can be
// abandoned as a unit (see below).
struct Attempt {
    Attempt(Strategy& strategy, std::function<void()> body)
        : recorder(strategy), scheduler(recorder), test(std::move(body)) {}

    Recorder recorder;
    Scheduler scheduler;
    std::function<void()> test;
};

}  // namespace

Exploration explore(Strategy& strategy, std::size_t maxRuns, std::function<void()> test) {
    Exploration result;

    while (result.runs < maxRuns) {
        ++result.runs;
        auto attempt = std::make_unique<Attempt>(strategy, test);

        // The test runs on its own root thread so that this thread is free to
        // notice the run has ended, even when it ended in a deadlock.
        std::thread root([a = attempt.get()] { run(a->scheduler, a->test); });
        attempt->scheduler.waitUntilDone();

        std::optional<Bug> bug = attempt->scheduler.bug();
        if (bug) {
            result.bug = std::move(bug);
            result.schedule = attempt->recorder.choices();
        }

        if (result.bug && result.bug->kind == Bug::Kind::Deadlock) {
            // Deadlocked threads are blocked forever by definition, so they can
            // never be joined. Abandon them: detach the root and leak this run's
            // state, so they keep waiting on memory that is never freed rather
            // than on a destroyed condition variable.
            // ponytail: leaks one run per deadlock found; exploration stops at
            // the first bug, so that is one run. Unwinding them instead needs
            // an abort mode that throws through every blocked primitive.
            root.detach();
            static_cast<void>(attempt.release());
            return result;
        }

        root.join();
        if (result.bug || !strategy.hasMoreSchedules()) break;
    }
    return result;
}

void check(bool condition, const std::string& message) {
    if (!condition) detail::active->reportBug({Bug::Kind::AssertionFailure, message});
}

}  // namespace il
