#pragma once

#include "il/strategy.h"

#include <filesystem>
#include <vector>

namespace il {

// Wraps the strategy that is really choosing and writes down every choice.
// Being a Strategy itself means the Scheduler cannot tell it is there.
class Recorder final : public Strategy {
public:
    explicit Recorder(Strategy& inner);

    ThreadId pick(const std::vector<ThreadId>& enabled) override;
    bool hasMoreSchedules() const override;

    // One entry per decision point, in order. Feed it to ReplayStrategy.
    const std::vector<ThreadId>& choices() const;

private:
    Strategy& inner_;
    std::vector<ThreadId> choices_;
};

// Schedule file: plain text, one thread id per line, '#' starts a comment.
// Human-readable and diffable on purpose: a failing schedule is something you
// attach to a bug report and read, not just a blob you feed back in.
void saveSchedule(const std::filesystem::path& path, const std::vector<ThreadId>& schedule);

// Throws std::runtime_error naming the file and line if it cannot be read or
// a line is not a thread id. The file comes from outside the program, so it
// is validated rather than trusted.
std::vector<ThreadId> loadSchedule(const std::filesystem::path& path);

}  // namespace il
