#pragma once

#include <cstddef>

namespace il {

using ThreadId = std::size_t;

// A tagged record of what a thread is about to do. Plain data on purpose:
// thousands are created per run and they are stored by value, never executed.
struct Operation {
    enum class Kind {
        Lock, Unlock, Read, Write,
        AtomicLoad, AtomicStore,
        ThreadStart, ThreadJoin
    };
    ThreadId threadId;
    Kind     kind;
    void*    target;   // which mutex / which variable / which thread
};

}  // namespace il
