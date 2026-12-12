#pragma once

#include "il/scheduler.h"

namespace il {

// A plain shared variable whose reads and writes are decision points.
// `x = x + 1` on a raw int is invisible to the scheduler, so it could never
// switch threads between the read and the write, which is exactly where the
// lost-update bug lives. Wrapping the variable makes that gap schedulable.
template <typename T>
class shared {
public:
    explicit shared(T initial = T{}) : value_(initial) {}

    T load() {
        detail::active->schedule({detail::self, Operation::Kind::Read, this});
        return value_;
    }

    void store(T value) {
        detail::active->schedule({detail::self, Operation::Kind::Write, this});
        value_ = value;
    }

private:
    T value_;
};

}  // namespace il
