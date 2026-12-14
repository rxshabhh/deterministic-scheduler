// The baseline interleave has to beat: the same lost-update program as the
// counter tests, run on plain OS threads with no scheduler. One trial per
// process; the exit code says whether an update was lost.
//
// The counter is std::atomic with a separate load and store rather than a
// plain int. The read-then-write gap, and so the lost update, is identical,
// but it is not undefined behaviour: with a plain int the compiler may merge
// or reorder the accesses and the measurement would describe the optimiser
// rather than the schedule.
//
// Usage: il_baseline [increments-per-thread = 2]
// Exit:  0 correct, 1 lost update, 2 bad argument.

#include <atomic>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <thread>

int main(int argc, char** argv) {
    int increments = 2;
    if (argc > 1) {
        const char* last = argv[1] + std::strlen(argv[1]);
        const auto [end, err] = std::from_chars(argv[1], last, increments);
        if (err != std::errc{} || end != last || increments < 1) {
            std::fprintf(stderr, "usage: %s [increments-per-thread >= 1]\n", argv[0]);
            return 2;
        }
    }

    std::atomic<int> counter{0};
    auto increment = [&] {
        for (int i = 0; i < increments; ++i) {
            const int seen = counter.load(std::memory_order_relaxed);
            counter.store(seen + 1, std::memory_order_relaxed);
        }
    };

    std::thread a(increment);
    std::thread b(increment);
    a.join();
    b.join();

    const int expected = 2 * increments;
    std::printf("%d / %d\n", counter.load(), expected);
    return counter.load() == expected ? 0 : 1;
}
