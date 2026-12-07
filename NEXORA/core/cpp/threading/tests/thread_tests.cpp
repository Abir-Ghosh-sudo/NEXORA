#include "nexora/threading/thread.hpp"

#include <atomic>
#include <cassert>
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>

using nexora::threading::Thread;
using namespace std::chrono_literals;

int main() {
    // Default state and basic callable invocation.
    Thread basic;
    assert(!basic.joinable());
    assert(!basic.join());
    assert(!basic.requestStop());

    std::atomic<int> result{0};
    assert(basic.start(
        [](int left, int right, std::atomic<int>* output) {
            output->store(left + right, std::memory_order_relaxed);
        },
        19,
        23,
        &result
    ));
    assert(basic.join());
    assert(!basic.joinable());
    assert(result.load(std::memory_order_relaxed) == 42);
    assert(!basic.join());

    // A stop-aware worker and duplicate-start rejection.
    Thread stoppable;
    std::atomic<bool> entered{false};
    std::atomic<bool> observedStop{false};

    assert(stoppable.start([&](std::stop_token token) {
        entered.store(true, std::memory_order_release);
        while (!token.stop_requested()) {
            std::this_thread::yield();
        }
        observedStop.store(true, std::memory_order_release);
    }));

    while (!entered.load(std::memory_order_acquire)) {
        std::this_thread::yield();
    }

    assert(stoppable.joinable());
    assert(!stoppable.start([] {}));
    assert(stoppable.requestStop());
    assert(!stoppable.requestStop());
    assert(stoppable.join());
    assert(observedStop.load(std::memory_order_acquire));
    assert(stoppable.getStopToken().stop_requested());

    // Independent workers can execute concurrently.
    Thread first;
    Thread second;
    std::atomic<int> completed{0};
    assert(first.start([&] { completed.fetch_add(1, std::memory_order_relaxed); }));
    assert(second.start([&] { completed.fetch_add(1, std::memory_order_relaxed); }));
    assert(first.join());
    assert(second.join());
    assert(completed.load(std::memory_order_relaxed) == 2);

    // Worker exceptions are captured rather than escaping the thread.
    Thread failing;
    assert(failing.start([] {
        throw std::runtime_error("worker failure");
    }));
    assert(failing.join());

    bool exceptionObserved = false;
    try {
        failing.rethrowIfFailed();
    } catch (const std::runtime_error& error) {
        exceptionObserved = true;
        assert(std::string(error.what()) == "worker failure");
    }
    assert(exceptionObserved);

    // A joined Thread object can be started again.
    std::atomic<int> restarted{0};
    assert(failing.start([&] {
        restarted.store(1, std::memory_order_relaxed);
    }));
    assert(failing.join());
    failing.rethrowIfFailed();
    assert(restarted.load(std::memory_order_relaxed) == 1);

    std::cout << "[PASS] Thread tests completed successfully.\n";
    return 0;
}
