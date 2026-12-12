#include "il/thread.h"

#include "il/scheduler.h"

namespace il {

// Why State needs no lock of its own: only the token holder ever touches it,
// and the token changes hands under the scheduler's mutex. That unlock/lock
// pair orders every write by one holder before every read by the next.

thread::thread(std::function<void()> body) : state_(std::make_unique<State>()) {
    Scheduler* scheduler = detail::active;
    state_->id = scheduler->registerThread();

    // Spawning is not a decision point: the child cannot be picked before it
    // exists, so there is no choice to make here. It becomes pickable at the
    // parent's next visible operation.
    thread_ = std::thread([scheduler, state = state_.get(), body = std::move(body)] {
        detail::self = state->id;
        scheduler->waitForTurn(state->id);

        body();

        state->finished = true;
        for (ThreadId joiner : state->joiners) scheduler->unblock(joiner);
        scheduler->finish(state->id);
    });
}

void thread::join() {
    Scheduler* scheduler = detail::active;
    const ThreadId self = detail::self;

    scheduler->schedule({self, Operation::Kind::ThreadJoin, state_.get()});
    while (!state_->finished) {
        state_->joiners.push_back(self);
        scheduler->block(self);
        scheduler->waitForTurn(self);
    }

    // The child has already called finish() and touches nothing shared after
    // it, so this real join cannot wait on the token we are holding.
    thread_.join();
}

void run(Scheduler& scheduler, const std::function<void()>& body) {
    detail::active = &scheduler;
    detail::self = scheduler.registerThread();
    scheduler.waitForTurn(detail::self);

    body();

    scheduler.finish(detail::self);
    detail::self = Scheduler::kNoThread;
    detail::active = nullptr;
}

}  // namespace il
