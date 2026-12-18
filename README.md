# C++20 Thread Pool with a Bounded Blocking Queue

A small, dependency-free thread pool demonstrating task scheduling, bounded producer/consumer coordination, result transport, and orderly shutdown using standard C++20 and the standard library.

## Features

- Fixed-size worker pool.
- Bounded multi-producer/multi-consumer task queue. Producers block while the queue is full, applying backpressure instead of allowing unbounded task growth.
- `submit()` accepts callables and arguments and returns `std::future` for the result.
- Exceptions thrown by tasks are transported to the corresponding future.
- Shutdown stops accepting new tasks, wakes blocked producers/consumers, drains accepted work, and joins workers.
- No third-party dependencies.

## Build and test

Requirements: a C++20 compiler, CMake 3.20+, and a platform with standard thread support.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Example

```cpp
#include "thread_pool.hpp"
#include <iostream>

int main() {
    ThreadPool pool(4, 16); // four workers, at most sixteen waiting tasks
    auto answer = pool.submit([](int a, int b) { return a + b; }, 20, 22);
    std::cout << answer.get() << '\n';
    pool.shutdown(); // optional; also called by the destructor
}
```

## Design notes

### Queue and backpressure

`BoundedBlockingQueue<T>` protects its queue and closed state with one mutex. `not_empty` and `not_full` condition variables coordinate consumers and producers. Waits use predicates to handle spurious wakeups. The queue's `close()` operation wakes both sides: pushes are rejected after close, while pops continue until previously accepted items have been drained.

### Task representation and result handling

`submit()` wraps a callable in `std::packaged_task` and stores it through a `shared_ptr` in a copyable queue closure. The future returned by the packaged task carries either the callable's result or its exception to the submitting thread.

### Shutdown semantics

Shutdown closes the queue and joins each worker. Workers exit only after the queue is both closed and empty, so tasks accepted before shutdown are drained. The class is deliberately non-copyable and non-movable because it owns worker threads. As with many thread-pool APIs, callers must not destroy the pool while other threads are concurrently invoking its methods; concurrent calls to `shutdown()` are not supported.

### Scope and limitations

This is an educational, general-purpose implementation, not a production trading scheduler. Submission can block when the queue is full. A task that submits another task to the same pool can therefore deadlock if all workers are blocked waiting for queue capacity or for nested work; callers should avoid synchronous nested submission. There is no task prioritization, cancellation, work stealing, or real-time scheduling guarantee.

## Test coverage

The test executable checks returned values, concurrent task completion, exception propagation, draining on shutdown, rejection after shutdown, and invalid worker-count configuration. Tests use only the C++ standard library.
