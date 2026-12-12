#pragma once

#include "il/operation.h"

#include <cstdint>
#include <random>
#include <vector>

namespace il {

// Answers one question: given the threads that could run, which one runs next?
// Called by the Scheduler under its own mutex, so implementations need no
// locking. `enabled` is never empty and is sorted ascending.
class Strategy {
public:
    virtual ~Strategy() = default;
    virtual ThreadId pick(const std::vector<ThreadId>& enabled) = 0;
    virtual bool hasMoreSchedules() const = 0;
};

// The fixed schedule from Steps 1-2: the next enabled thread after the one
// that just ran, wrapping around. Exactly one schedule, so no more after it.
// Use a fresh instance per run: it remembers the last thread it picked.
class RoundRobinStrategy final : public Strategy {
public:
    ThreadId pick(const std::vector<ThreadId>& enabled) override;
    bool hasMoreSchedules() const override;

private:
    // Thread 0 is handed the token at registration, without a pick.
    ThreadId last_ = 0;
};

// Picks uniformly at random. Same seed, same choices: that is what makes a
// random schedule reproducible before the Recorder exists.
class RandomStrategy final : public Strategy {
public:
    explicit RandomStrategy(std::uint64_t seed);

    ThreadId pick(const std::vector<ThreadId>& enabled) override;
    bool hasMoreSchedules() const override;

private:
    std::mt19937_64 rng_;
};

// Plays back a recorded schedule instead of choosing. Thread ids are stable
// across runs because threads are only ever spawned by the token holder, so
// they register in the same order every time.
class ReplayStrategy final : public Strategy {
public:
    explicit ReplayStrategy(std::vector<ThreadId> schedule);

    ThreadId pick(const std::vector<ThreadId>& enabled) override;
    bool hasMoreSchedules() const override;

    // Read after the run: true if the run did not follow the recording exactly.
    bool diverged() const;

private:
    std::vector<ThreadId> schedule_;
    std::size_t next_ = 0;
    bool diverged_ = false;
};

}  // namespace il
