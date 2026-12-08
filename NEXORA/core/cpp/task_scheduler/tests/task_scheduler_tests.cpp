#include "nexora/threading/task_scheduler.hpp"

#include <atomic>
#include <cassert>
#include <chrono>
#include <future>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using nexora::threading::ShutdownMode;
using nexora::threading::TaskCancelled;
using nexora::threading::TaskPriority;
using nexora::threading::TaskScheduler;
using namespace std::chrono_literals;

int main() {
    // Worker count is never zero, even when hardware_concurrency is unavailable.
    TaskScheduler fallbackScheduler(0);
    assert(fallbackScheduler.workerCount() == 1);
    fallbackScheduler.shutdown();

    // Result values, void tasks, arguments and exception propagation.
    TaskScheduler scheduler(2);
    assert(scheduler.workerCount() == 2);
    assert(scheduler.isAccepting());

    auto sum = scheduler.submit(
        [](int left, int right) { return left + right; },
        20,
        22
    );
    assert(sum.get() == 42);

    std::atomic<int> sideEffect{0};
    auto voidTask = scheduler.submit([&sideEffect] {
        sideEffect.store(7, std::memory_order_relaxed);
    });
    voidTask.get();
    assert(sideEffect.load(std::memory_order_relaxed) == 7);

    auto failed = scheduler.submit([]() -> int {
        throw std::runtime_error("scheduled task failure");
    });
    bool exceptionObserved = false;
    try {
        (void)failed.get();
    } catch (const std::runtime_error& error) {
        exceptionObserved = true;
        assert(std::string(error.what()) == "scheduled task failure");
    }
    assert(exceptionObserved);

    // With one worker held, queued tasks are selected by priority and FIFO
    // order within the same priority.
    TaskScheduler priorityScheduler(1);
    std::promise<void> workerStarted;
    std::promise<void> releaseWorker;
    auto releaseSignal = releaseWorker.get_future().share();

    auto blocker = priorityScheduler.submit([&] {
        workerStarted.set_value();
        releaseSignal.wait();
    });
    workerStarted.get_future().wait();

    std::vector<int> executionOrder;
    auto low = priorityScheduler.submit(TaskPriority::Low, [&] {
        executionOrder.push_back(3);
    });
    auto normal = priorityScheduler.submit(TaskPriority::Normal, [&] {
        executionOrder.push_back(2);
    });
    auto highFirst = priorityScheduler.submit(TaskPriority::High, [&] {
        executionOrder.push_back(1);
    });
    auto highSecond = priorityScheduler.submit(TaskPriority::High, [&] {
        executionOrder.push_back(4);
    });

    assert(priorityScheduler.pendingTaskCount() == 4);
    releaseWorker.set_value();

    blocker.get();
    highFirst.get();
    highSecond.get();
    normal.get();
    low.get();

    assert((executionOrder == std::vector<int>{1, 4, 2, 3}));
    priorityScheduler.shutdown();
    assert(!priorityScheduler.isAccepting());

    bool rejectedAfterShutdown = false;
    try {
        (void)priorityScheduler.submit([] {});
    } catch (const std::runtime_error&) {
        rejectedAfterShutdown = true;
    }
    assert(rejectedAfterShutdown);

    // CancelPending fails queued futures explicitly while allowing active work
    // to finish.
    TaskScheduler cancellationScheduler(1);
    std::promise<void> activeStarted;
    std::promise<void> releaseActive;
    auto activeRelease = releaseActive.get_future().share();

    auto active = cancellationScheduler.submit([&] {
        activeStarted.set_value();
        activeRelease.wait();
    });
    activeStarted.get_future().wait();

    auto cancelled = cancellationScheduler.submit([] {
        return 99;
    });

    std::thread shutdownThread([&] {
        cancellationScheduler.shutdown(ShutdownMode::CancelPending);
    });

    // shutdown() cancels queued work before waiting for the active worker.
    assert(cancelled.wait_for(2s) == std::future_status::ready);
    releaseActive.set_value();
    active.get();
    shutdownThread.join();

    bool cancellationObserved = false;
    try {
        (void)cancelled.get();
    } catch (const TaskCancelled&) {
        cancellationObserved = true;
    }
    assert(cancellationObserved);
    assert(!cancellationScheduler.isAccepting());

    // Shutdown is idempotent.
    cancellationScheduler.shutdown();
    scheduler.shutdown();

    std::cout << "[PASS] Task Scheduler tests completed successfully.\n";
    return 0;
}
