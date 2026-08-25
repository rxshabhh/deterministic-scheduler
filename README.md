## Overview
Concurrency bugs, such as race conditions, are notoriously difficult to reproduce. Because threads execute in parallel and share memory, the operating system's rapid context switching creates thousands of possible execution orders (interleavings). For example, just two threads executing 10 operations each yield $\binom{20}{10} = 184,756$ possible interleavings. 

While most schedules run flawlessly, rare interleavings—often triggered in production by unpredictable CPU loads or network delays—can cause silent data corruption (race conditions) or system freezes (deadlocks). 

This project is a library that acts as a **custom deterministic thread scheduler**. It actively explores thread interleavings to uncover hidden concurrency bugs, logs the exact schedule that caused the failure, and replays it deterministically for consistent debugging.

## How It Works

To achieve deterministic replay and efficient bug tracking, this library focuses strictly on **visible operations**: Synchronization events (locks, unlocks) and shared memory accesses.

### 1. Detecting Races via Vector Clocks
A simple lock can prevent races but introduces the risk of deadlocks. To detect data races without relying on locks, this library implements **Vector Clocks** (inspired by ThreadSanitizer). 
* Vector clocks mathematically track the *happens-before* relationship between events. 
* If Thread B reads a variable modified by Thread A, but Thread B's vector clock shows it has no chronological knowledge of Thread A's write, a race condition is flagged.

### 2. Taming the Search Space via Preemption Bounding
Testing every possible interleaving requires exponential time. To solve this, the library utilizes **Preemption Bounding**, a concept introduced in Microsoft's CHESS paper (2008). 
* Empirical data proves that almost all real-world concurrency bugs manifest with very few thread preemptions.
* By restricting our scheduler to explore interleavings with only 0, 1, or $\le 2$ preemptions, we reduce the search space from factorial to polynomial complexity, making exhaustive testing highly efficient.

## System Design

<img width="887" height="798" alt="image" src="https://github.com/user-attachments/assets/a964cce4-f469-4a0d-a464-e9318a1f5eb4" />


### Core Architecture
To achieve strict determinism and reliable testing, this system entirely sacrifices parallelism. **At any given instant, exactly one test thread is allowed to run while all others remain frozen.** 

### Execution Flow
An **Explorer** coordinates multiple test runs, each representing a unique thread interleaving. During a single run, the execution follows a strict, step-by-step cycle:

*   **Instrumented Primitives:** Threads never execute operations directly. Instead, they announce their intended action (e.g., acquiring a lock, writing a variable) and immediately go to sleep.
*   **Scheduler & Strategy:** The Scheduler categorizes threads as *enabled*, *blocked*, or *done*. The Strategy then selects exactly one *enabled* thread to proceed.
*   **Tracking & Detection:** The **Recorder** logs the Strategy's choice to document the specific schedule. **Vector Clocks** update to establish "happens-before" relationships, and **Detectors** continuously monitor for race conditions, deadlocks, or assertion failures.
*   **Single-Step Execution:** The selected thread is handed the token, wakes up, performs its **one** approved operation, announces its next intent, and instantly freezes again.

This cycle repeats until all threads finish. The Explorer then resets the system and begins a new run, utilizing a different schedule to test a new permutation of thread interactions.

## Built with

C++20 · CMake · GoogleTest · GCC/Clang

**No external dependencies.** Threading, scheduling, vector clocks,
schedule serialization, and CLI parsing are all implemented from scratch
on the standard library.
