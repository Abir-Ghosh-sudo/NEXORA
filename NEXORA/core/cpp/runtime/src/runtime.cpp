#include <nexora/runtime/runtime.hpp>

#include <memory>
#include <mutex>
#include <string>
#include <utility>

#include <nexora/logging/console_sink.hpp>
#include <nexora/diagnostics/diagnostic_event_factory.hpp>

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
diagnostics::DiagnosticManager Runtime::diagnostics_{};
diagnostics::LoggerDiagnosticSink Runtime::diagnostic_sink_{Runtime::logger_};
diagnostics::DiagnosticDispatcher Runtime::diagnostic_dispatcher_{
    Runtime::diagnostics_, Runtime::diagnostic_sink_
};

logging::Logger& Runtime::logger() noexcept {
    return logger_;
}

diagnostics::DiagnosticManager& Runtime::diagnostics() noexcept {
    return diagnostics_;
}

bool Runtime::reportDiagnostic(
    diagnostics::DiagnosticSeverity severity,
    diagnostics::DiagnosticCode code,
    std::string message,
    diagnostics::DiagnosticLocation location
) noexcept {
    if (!diagnostics::isValidDiagnosticSeverity(severity) || message.empty()) {
        return false;
    }

    try {
        auto event = diagnostics::DiagnosticEventFactory::create(
            severity, code, std::move(message), location
        );
        diagnostic_dispatcher_.dispatch(event);
        return true;
    } catch (...) {
        // A diagnostic must never destabilize the runtime being diagnosed.
        return false;
    }
}

void Runtime::flushDiagnostics() noexcept {
    try {
        diagnostic_dispatcher_.flush();
    } catch (...) {
        // Flushing diagnostics is best-effort during shutdown/error paths.
    }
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
