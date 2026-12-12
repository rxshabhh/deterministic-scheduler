#pragma once

#include "il/operation.h"

#include <limits>
#include <vector>

namespace il {

// A mutex whose lock and unlock are decision points. Use it through
// std::lock_guard / std::unique_lock, never by calling lock()/unlock() directly.
//
// There is no real lock inside: only one test thread runs at a time, so the
// "lock" is just bookkeeping, and contention is modelled by blocking the
// thread in the scheduler rather than in the OS.
class mutex {
public:
    mutex() = default;

    // Copying a mutex would duplicate its owner and waiter list, which is
    // meaningless, so this is the one place Rule of Zero gives the wrong answer.
    mutex(const mutex&) = delete;
    mutex& operator=(const mutex&) = delete;

    void lock();
    void unlock();

private:
    static constexpr ThreadId kNobody = std::numeric_limits<ThreadId>::max();

    ThreadId owner_ = kNobody;
    std::vector<ThreadId> waiters_;
};

}  // namespace il
