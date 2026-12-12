#include "il/strategy.h"

namespace il {

ThreadId RoundRobinStrategy::pick(const std::vector<ThreadId>& enabled) {
    // The thread that last got the token is the one asking now, so "first
    // enabled id after last_" is "the next thread after me".
    ThreadId next = enabled.front();
    for (ThreadId id : enabled) {
        if (id > last_) {
            next = id;
            break;
        }
    }
    last_ = next;
    return next;
}

bool RoundRobinStrategy::hasMoreSchedules() const { return false; }

}  // namespace il
