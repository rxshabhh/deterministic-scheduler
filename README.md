# interleave

[![CI](https://github.com/rxshabhh/deterministic-scheduler/actions/workflows/ci.yml/badge.svg)](https://github.com/rxshabhh/deterministic-scheduler/actions/workflows/ci.yml)

A deterministic concurrency bug finder for C++20. It runs a multithreaded test
under its own scheduler, choosing the thread interleaving itself instead of
leaving it to the OS. When an interleaving exposes a bug, it saves the exact
schedule to a text file, and that file reproduces the bug identically, every time.

It is a small implementation of the idea behind Microsoft Research's
[CHESS](https://www.microsoft.com/en-us/research/publication/finding-and-reproducing-heisenbugs-in-concurrent-programs/)
(OSDI 2008), written from scratch on the standard library.

## Results

The same unlocked counter (2 threads × 2 increments) in each row:

| | Lost update exposed | Reproducible afterwards? |
|---|---|---|
| Plain `std::thread`, idle machine | 7 / 1000 runs (0.7%) | No |
| Plain `std::thread`, all 12 cores busy | 178 / 1000 runs (17.8%) | No |
| interleave, one random schedule per run | 729 / 1000 runs (72.9%) | Yes: replays 100% from the saved schedule |

- Plain-thread rates measured on an i5-12450H (12 logical cores, WSL2). See
  [`baseline/results.txt`](baseline/results.txt), and re-measure on your own
  machine with [`baseline/run_baseline.sh`](baseline/run_baseline.sh).
- The interleave rate does not depend on the machine, because a schedule is
  fully determined by its seed.
- The explorer found this bug on its first run, and a two-mutex deadlock on
  its second, each in under 1 ms.

The rest of the comparison is the part the table can't show. A failing plain
run tells you nothing about *why* it failed, and a deadlocked plain run just
hangs. interleave hands you the interleaving that failed.

## Example

```cpp
#include "il/explorer.h"
#include "il/recorder.h"
#include "il/shared.h"
#include "il/strategy.h"
#include "il/thread.h"

#include <cstdio>

// Two threads each increment a shared counter twice, with no lock.
void counterTest() {
    il::shared<int> counter{0};
    auto increment = [&] {
        for (int i = 0; i < 2; ++i) counter.store(counter.load() + 1);
    };
    il::thread a(increment);
    il::thread b(increment);
    a.join();
    b.join();
    il::check(counter.load() == 4, "lost update: counter != 4");
}

int main() {
    il::RandomStrategy random(/*seed=*/1);
    const il::Exploration found = il::explore(random, /*maxRuns=*/1000, counterTest);
    if (!found.bug) return 0;

    std::printf("found after %zu run(s): %s\n", found.runs, found.bug->message.c_str());
    il::saveSchedule("lost_update.schedule", found.schedule);

    // Any time later: the same interleaving, the same bug, every time.
    il::ReplayStrategy replay(il::loadSchedule("lost_update.schedule"));
    il::explore(replay, 1, counterTest);
}
```

```
found after 1 run(s): lost update: counter != 4
```

The schedule file is plain text, so you can diff it, attach it to a bug report,
or edit it by hand:

```
# interleave schedule v1
# one line per decision point: the thread that was given the token
2
0
1
...
```

## How it works

![Architecture](docs/architecture.png)

**The core invariant:** at any instant, at most one test thread is running.
Every other thread is blocked, waiting for permission.

If two threads really ran at once, their order would be unknown, so it could not
be recorded or replayed. interleave gives up parallelism to get determinism. It
is slow by design: it is a testing tool, not a runtime.

One decision point goes like this:

1. A thread reaches a *visible operation*: a lock, an unlock, a shared read or
   write, or a join. It announces the operation and hands the scheduler the token.
2. The **Strategy** picks which enabled thread runs next. The **Recorder** logs
   that choice.
3. The chosen thread performs exactly one operation, then asks again.

The **Explorer** runs the whole test from scratch, once per schedule, until it
finds a bug or uses up its budget.

| Component | What it does |
|---|---|
| `il::thread`, `il::mutex`, `il::shared<T>` | Instrumented primitives: the tool's only view of the program |
| `Scheduler` | Owns the turn token; tracks each thread as enabled, blocked or finished |
| `RandomStrategy`, `RoundRobinStrategy`, `ReplayStrategy` | Answer "which thread runs next?" |
| `Recorder`, `saveSchedule`, `loadSchedule` | Record choices; read and write schedule files |
| `explore`, `il::check` | The outer loop and assertions; detects deadlocks |

## Design decisions

- **Primitives have no internal locks.** Only the thread holding the token
  touches mutex or thread state. The token changes hands under the scheduler's
  mutex, and that release/acquire orders each holder's writes before the next
  holder's reads. ThreadSanitizer in CI confirms it.
- **Deadlock means "nobody enabled, someone blocked."** Only a running thread
  can unblock another, so this is exact. No timeouts are involved.
- **Deadlocked runs are abandoned, not unwound.** Their threads can never be
  joined, so the explorer detaches them and deliberately leaks that run's state.
  Exploration stops at the first bug, so the leak is bounded to one run.
- **The random strategy uses `rng() % n`, not `std::uniform_int_distribution`.**
  The distribution's algorithm differs between standard libraries, and that
  would make one seed produce different schedules under GCC and Clang.
- **Replay detects divergence.** If the program changed since the schedule was
  recorded, replay reports it instead of silently following a different path.

## Limitations

- **Only sees `il::` primitives.** Code that uses `std::mutex` directly, or
  third-party libraries, is invisible to the scheduler. Testing arbitrary
  binaries would need binary instrumentation, which is out of scope.
- **Only explores sequentially consistent executions.** One thread runs at a
  time, so bugs that depend on CPU memory reordering (relaxed atomics, store
  buffering) cannot be found. Tools like Relacy and CDSChecker target that
  class of bug.
- **Random search finds bugs; it does not prove their absence.** A clean
  exploration means "no bug in the schedules tried."

## Build and test

Requires CMake ≥ 3.20, Ninja, and GCC 13+ or Clang 17+.

```bash
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

CI runs 27 GoogleTest tests on GCC 13 and Clang 18 with `-Werror`, plus a
ThreadSanitizer job. The library has no third-party dependencies; GoogleTest
is fetched for the tests only.

## Future work (not implemented)

- **Preemption bounding:** CHESS found that most bugs need only one or two
  forced thread switches. Exploring those schedules first makes systematic
  search practical.
- **Data race detection with vector clocks:** flag unsynchronized accesses
  even on schedules where the result happens to come out correct.

## Prior art

[CHESS](https://www.microsoft.com/en-us/research/publication/finding-and-reproducing-heisenbugs-in-concurrent-programs/)
(the blueprint), [rr](https://rr-project.org/),
[Coyote](https://microsoft.github.io/coyote/),
[Relacy](https://github.com/dvyukov/relacy), CDSChecker,
[Loom](https://github.com/tokio-rs/loom) (Rust).

## License

Apache 2.0