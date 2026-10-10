#pragma once

#include <condition_variable>
#include <cstddef>
#include <limits>
#include <mutex>
#include <vector>

namespace il {

using ThreadId = std::size_t;

class Scheduler {
public:
    // constexpr: resolved at compile time, no runtime work.
    static constexpr ThreadId kNoThread = std::numeric_limits<ThreadId>::max();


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

private:
    enum class State { Enabled, Blocked, Finished };

    // Sets self's new state, then passes the token to the next enabled thread.
    void leave(ThreadId self, State newState);

    std::mutex mutex_;
    std::condition_variable cv_;

    ThreadId current_{kNoThread};  // the token: the one thread allowed to run
    std::vector<State> states_;    // indexed by ThreadId
};

}  // namespace il
