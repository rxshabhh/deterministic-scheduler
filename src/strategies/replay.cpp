#include "il/strategy.h"

#include <algorithm>
#include <utility>

namespace il {

ReplayStrategy::ReplayStrategy(std::vector<ThreadId> schedule)
    : schedule_(std::move(schedule)) {}

ThreadId ReplayStrategy::pick(const std::vector<ThreadId>& enabled) {
    if (next_ < schedule_.size()) {
        const ThreadId wanted = schedule_[next_++];
        if (std::find(enabled.begin(), enabled.end(), wanted) != enabled.end()) {
            return wanted;
        }
    }
    // The program no longer matches the recording (it was edited, or the file
    // belongs to another test). Keep the run going so it can finish, and flag
    // it: a replay that silently went somewhere else would be worse than none.
    diverged_ = true;
    return enabled.front();
}

bool ReplayStrategy::hasMoreSchedules() const { return false; }

bool ReplayStrategy::diverged() const {
    // Leftover choices also count: the run took fewer decisions than recorded.
    return diverged_ || next_ != schedule_.size();
}

}  // namespace il
