#include "il/scheduler.h"

namespace il {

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


        // Placeholder for Strategy::pick in Step 3.
        current_ = kNoThread;
        const std::size_t n = states_.size();
        for (std::size_t step = 1; step <= n; ++step) {
            const ThreadId candidate = (self + step) % n;
            if (states_[candidate] == State::Enabled) {
                current_ = candidate;
                break;
            }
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
