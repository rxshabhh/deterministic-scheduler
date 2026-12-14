#pragma once

#include "il/bug.h"
#include "il/operation.h"

#include <condition_variable>
#include <limits>
#include <mutex>
#include <optional>
#include <vector>

namespace il {

class Strategy;

class Scheduler {
public:
    // constexpr: resolved at compile time, no runtime work.
    static constexpr ThreadId kNoThread = std::numeric_limits<ThreadId>::max();

    // Borrowed, not owned: the Explorer keeps one strategy alive across many
    // runs, each with a fresh Scheduler.
    explicit Scheduler(Strategy& strategy);

    ThreadId registerThread();

    // Sleeps until the token is ours.
    void waitForTurn(ThreadId id);

    // Each of these is called by the token holder and gives the token away.
    void yield(ThreadId self);   // stays enabled, may be picked again
    void block(ThreadId self);   // not pickable until unblock()
    void finish(ThreadId self);  // never pickable again

    // The token does not move: the caller (the unlocker) keeps running. The
    // unblocked thread is merely eligible at the next decision point.
    void unblock(ThreadId id);

    // The decision point every primitive goes through before a visible
    // operation: give the token away, wait to be picked again, log the op.
    // Returns with the caller holding the token, free to perform op.
    void schedule(const Operation& op);

    // Every operation in the order the threads were allowed to perform it.
    std::vector<Operation> trace() const;

    // Records a bug found during this run. Only the first one is kept: later
    // ones are usually knock-on effects of it.
    void reportBug(Bug bug);
    std::optional<Bug> bug() const;

    // Called from outside the run (the Explorer). Returns once no thread can
    // run any more: either all finished, or the run deadlocked.
    void waitUntilDone();

private:
    enum class State { Enabled, Blocked, Finished };

    // Sets self's new state, then passes the token to the next enabled thread.
    void leave(ThreadId self, State newState);

    Strategy& strategy_;

    mutable std::mutex mutex_;
    std::condition_variable cv_;

    ThreadId current_{kNoThread};  // the token: the one thread allowed to run
    std::vector<State> states_;    // indexed by ThreadId
    std::vector<Operation> trace_;
    bool done_ = false;
    std::optional<Bug> bug_;
};

namespace detail {

// How a primitive finds "which scheduler" and "who am I" without the test
// passing them into every call. Set by il::run and il::thread.
// ponytail: one global scheduler per process; the Explorer (Step 5) owns it.
inline Scheduler* active = nullptr;
inline thread_local ThreadId self = Scheduler::kNoThread;

}  // namespace detail

}  // namespace il
