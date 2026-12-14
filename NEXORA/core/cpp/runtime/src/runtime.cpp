#include <nexora/runtime/runtime.hpp>

#include <memory>
#include <mutex>
#include <string>

#include <nexora/logging/console_sink.hpp>

namespace nexora::runtime {
namespace {

std::once_flag console_sink_once;

void logLifecycle(
    logging::LogLevel level,
    const char* message
) noexcept {
    try {
        Runtime::logger().log(level, std::string(message));
    } catch (...) {
        // Logging must never terminate or corrupt a lifecycle transition.
    }
}

} // namespace

std::atomic<RuntimeState> Runtime::state_{
    RuntimeState::Uninitialized
};

logging::Logger Runtime::logger_{logging::LogLevel::Info};

logging::Logger& Runtime::logger() noexcept {
    return logger_;
}

RuntimeResult Runtime::initialize() noexcept {
    RuntimeState expected = RuntimeState::Uninitialized;

    if (!state_.compare_exchange_strong(
            expected,
            RuntimeState::Initializing,
            std::memory_order_acq_rel,
            std::memory_order_acquire)) {
        if (expected == RuntimeState::Initialized) {
            return RuntimeResult::AlreadyInitialized;
        }
        return RuntimeResult::InvalidState;
    }

    try {
        std::call_once(console_sink_once, [] {
            logger_.addSink(std::make_shared<logging::ConsoleSink>());
        });
    } catch (...) {
        state_.store(RuntimeState::Failed, std::memory_order_release);
        return RuntimeResult::InitializationFailed;
    }

    logLifecycle(logging::LogLevel::Info, "NEXORA runtime initialization started");
    state_.store(RuntimeState::Initialized, std::memory_order_release);
    logLifecycle(logging::LogLevel::Info, "NEXORA runtime initialized");

    return RuntimeResult::Success;
}

ShutdownResult Runtime::shutdown() noexcept {
    RuntimeState expected = RuntimeState::Initialized;

    if (!state_.compare_exchange_strong(
            expected,
            RuntimeState::Stopping,
            std::memory_order_acq_rel,
            std::memory_order_acquire)) {
        if (expected == RuntimeState::Stopped ||
            expected == RuntimeState::Uninitialized) {
            return ShutdownResult::AlreadyStopped;
        }
        return ShutdownResult::InvalidState;
    }

    logLifecycle(logging::LogLevel::Info, "NEXORA runtime shutting down");
    state_.store(RuntimeState::Stopped, std::memory_order_release);
    return ShutdownResult::Success;
}

RuntimeState Runtime::state() noexcept {
    return state_.load(std::memory_order_acquire);
}

bool Runtime::isInitialized() noexcept {
    return state() == RuntimeState::Initialized;
}

bool Runtime::hasFailed() noexcept {
    return state() == RuntimeState::Failed;
}

} // namespace nexora::runtime
