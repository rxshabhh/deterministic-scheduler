#pragma once

#include "il/operation.h"

#include <functional>
#include <memory>
#include <thread>
#include <vector>

namespace il {

class Scheduler;

// A test thread. Runs body only when the scheduler hands it the token.
// Like std::thread, it must be joined before it is destroyed.
class thread {
public:
    explicit thread(std::function<void()> body);

    // A visible operation: blocks (in scheduler terms) until the thread finishes.
    void join();

private:
    // Heap-allocated so the running body can keep a stable pointer to it even
    // if this il::thread object is moved.
    struct State {
        ThreadId id{};
        bool finished = false;
        std::vector<ThreadId> joiners;  // threads blocked in join() on us
    };

    std::unique_ptr<State> state_;
    std::thread thread_;
};

// Runs body on the calling thread as a registered test thread, so the test's
// own main thread takes part in the schedule (it spawns and joins). The
// scheduler must be fresh: the first registered thread is given the token.
void run(Scheduler& scheduler, const std::function<void()>& body);

}  // namespace il
