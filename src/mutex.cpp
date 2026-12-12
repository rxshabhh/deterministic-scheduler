#include "il/mutex.h"

#include "il/scheduler.h"

#include <cassert>

namespace il {

// owner_ and waiters_ need no lock of their own for the same reason as
// il::thread's State: only the token holder touches them.

void mutex::lock() {
    Scheduler* scheduler = detail::active;
    const ThreadId self = detail::self;

    scheduler->schedule({self, Operation::Kind::Lock, this});

    // A loop, not an if: unlock() wakes every waiter, and another one may be
    // picked first and take the lock before we run again.
    while (owner_ != kNobody) {
        waiters_.push_back(self);
        scheduler->block(self);
        scheduler->waitForTurn(self);
    }
    owner_ = self;
}

void mutex::unlock() {
    Scheduler* scheduler = detail::active;
    const ThreadId self = detail::self;

    scheduler->schedule({self, Operation::Kind::Unlock, this});
    assert(owner_ == self && "il::mutex unlocked by a thread that does not own it");

    owner_ = kNobody;
    // Waking all of them (not one) keeps the choice of who gets the lock with
    // the scheduler, which is the whole point.
    for (ThreadId waiter : waiters_) scheduler->unblock(waiter);
    waiters_.clear();
}

}  // namespace il
