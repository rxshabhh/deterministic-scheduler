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

RandomStrategy::RandomStrategy(std::uint64_t seed) : rng_(seed) {}

ThreadId RandomStrategy::pick(const std::vector<ThreadId>& enabled) {
    // Not std::uniform_int_distribution: its algorithm is left to each standard
    // library, so one seed would give different schedules under GCC and Clang.
    // mt19937_64's output sequence is fixed by the standard. The modulo bias is
    // ~n / 2^64, irrelevant for a handful of threads.
    return enabled[rng_() % enabled.size()];
}

// Random can always produce another schedule; the Explorer decides when to stop.
bool RandomStrategy::hasMoreSchedules() const { return true; }

}  // namespace il
