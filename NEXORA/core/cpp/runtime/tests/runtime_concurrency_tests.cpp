#include <nexora/runtime/runtime.hpp>

#include <array>
#include <atomic>
#include <barrier>
#include <cstdlib>
#include <iostream>
#include <thread>

namespace {
constexpr std::size_t threadCount = 16;

bool acceptedInitializeResult(nexora::runtime::RuntimeResult result)
{
    using nexora::runtime::RuntimeResult;
    return result == RuntimeResult::Success ||
           result == RuntimeResult::AlreadyInitialized ||
           result == RuntimeResult::InvalidState;
}

bool acceptedShutdownResult(nexora::runtime::ShutdownResult result)
{
    using nexora::runtime::ShutdownResult;
    return result == ShutdownResult::Success ||
           result == ShutdownResult::AlreadyStopped ||
           result == ShutdownResult::InvalidState;
}
} // namespace

int main()
{
    using namespace nexora::runtime;

    std::barrier initializeGate(static_cast<std::ptrdiff_t>(threadCount));
    std::array<std::thread, threadCount> initializers;
    std::atomic<std::size_t> initializeSuccesses{0};
    std::atomic<bool> initializeResultsValid{true};

    for (auto& worker : initializers) {
        worker = std::thread([&] {
            initializeGate.arrive_and_wait();
            const auto result = Runtime::initialize();
            if (result == RuntimeResult::Success) {
                initializeSuccesses.fetch_add(1, std::memory_order_relaxed);
            }
            if (!acceptedInitializeResult(result)) {
                initializeResultsValid.store(false, std::memory_order_relaxed);
            }
        });
    }
    for (auto& worker : initializers) {
        worker.join();
    }

    if (!initializeResultsValid.load(std::memory_order_relaxed) ||
        initializeSuccesses.load(std::memory_order_relaxed) != 1 ||
        Runtime::state() != RuntimeState::Initialized) {
        std::cerr << "[FAIL] Concurrent initialization must produce one successful transition.\n";
        return EXIT_FAILURE;
    }

    std::barrier shutdownGate(static_cast<std::ptrdiff_t>(threadCount));
    std::array<std::thread, threadCount> shutdownWorkers;
    std::atomic<std::size_t> shutdownSuccesses{0};
    std::atomic<bool> shutdownResultsValid{true};

    for (auto& worker : shutdownWorkers) {
        worker = std::thread([&] {
            shutdownGate.arrive_and_wait();
            const auto result = Runtime::shutdown();
            if (result == ShutdownResult::Success) {
                shutdownSuccesses.fetch_add(1, std::memory_order_relaxed);
            }
            if (!acceptedShutdownResult(result)) {
                shutdownResultsValid.store(false, std::memory_order_relaxed);
            }
        });
    }
    for (auto& worker : shutdownWorkers) {
        worker.join();
    }

    if (!shutdownResultsValid.load(std::memory_order_relaxed) ||
        shutdownSuccesses.load(std::memory_order_relaxed) != 1 ||
        Runtime::state() != RuntimeState::Stopped) {
        std::cerr << "[FAIL] Concurrent shutdown must produce one successful transition.\n";
        return EXIT_FAILURE;
    }

    std::cout << "[PASS] Concurrent runtime lifecycle transitions are serialized.\n";
    return EXIT_SUCCESS;
}
