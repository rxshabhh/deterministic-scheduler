#include "il/scheduler.h"

#include "il/strategy.h"

#include <algorithm>
#include <cassert>

namespace il {

Scheduler::Scheduler(Strategy& strategy) : strategy_(strategy) {}

ThreadId Scheduler::registerThread() {
    std::lock_guard<std::mutex> guard(mutex_);
    states_.push_back(State::Enabled);
    const ThreadId id = states_.size() - 1;

    // Only thread 0 gets the token here. Once everyone has finished, current_
    // is kNoThread again, and a late registration must not grab it.
    if (id == 0) current_ = 0;
    return id;
}

void Scheduler::waitForTurn(ThreadId id) {
    std::unique_lock<std::mutex> lock(mutex_);
    cv_.wait(lock, [this, id] { return current_ == id; });
}

void Scheduler::leave(ThreadId self, State newState) {
    {
        std::lock_guard<std::mutex> guard(mutex_);
        states_[self] = newState;


        // Built in id order, which is the "sorted ascending" Strategy promises.
        std::vector<ThreadId> enabled;
        for (ThreadId id = 0; id < states_.size(); ++id) {
            if (states_[id] == State::Enabled) enabled.push_back(id);
        }

        // Nobody enabled: either everyone finished, or a deadlock. Step 5
        // tells the two apart; for now the token simply goes to nobody.
        if (enabled.empty()) {
            current_ = kNoThread;
        } else {
            current_ = strategy_.pick(enabled);
            assert(std::find(enabled.begin(), enabled.end(), current_) != enabled.end()
                   && "Strategy picked a thread that is not enabled");
        }
    }
    // Notify after releasing the mutex so woken threads don't immediately
    // block on it. notify_all because every waiter has a different predicate.
    cv_.notify_all();
}

void Scheduler::yield(ThreadId self)  { leave(self, State::Enabled); }
void Scheduler::block(ThreadId self)  { leave(self, State::Blocked); }
void Scheduler::finish(ThreadId self) { leave(self, State::Finished); }

void Scheduler::unblock(ThreadId id) {
    // No notify: current_ is unchanged, so nobody has anything new to wake for.
    std::lock_guard<std::mutex> guard(mutex_);
    states_[id] = State::Enabled;
}

void Scheduler::schedule(const Operation& op) {
    yield(op.threadId);
    waitForTurn(op.threadId);

    // Logged after we are picked, so the trace is the order ops were performed.
    std::lock_guard<std::mutex> guard(mutex_);
    trace_.push_back(op);
}

std::vector<Operation> Scheduler::trace() const {
    std::lock_guard<std::mutex> guard(mutex_);
    return trace_;
}

}  // namespace il
