#include <atomic>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include <nexora/diagnostics/logger_diagnostic_sink.hpp>
#include <nexora/logging/log_sink.hpp>
#include <nexora/runtime/runtime.hpp>

namespace {

class CaptureSink final : public nexora::logging::LogSink {
public:
    void write(std::string_view message) override {
        std::lock_guard<std::mutex> lock(mutex_);
        messages_.emplace_back(message);
    }

    [[nodiscard]] std::vector<std::string> snapshot() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return messages_;
    }

private:
    mutable std::mutex mutex_;
    std::vector<std::string> messages_;
};

class ThrowingSink final : public nexora::logging::LogSink {
public:
    void write(std::string_view) override {
        throw std::runtime_error("intentional sink failure");
    }
};

bool contains(const std::string& value, std::string_view fragment) {
    return value.find(fragment) != std::string::npos;
}

bool check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        return false;
    }
    return true;
}

bool testSeverityBridge() {
    using namespace nexora::diagnostics;
    using namespace nexora::logging;

    Logger logger{LogLevel::Trace};
    auto capture = std::make_shared<CaptureSink>();
    logger.addSink(capture);
    LoggerDiagnosticSink bridge{logger};

    constexpr DiagnosticSeverity severities[] = {
        DiagnosticSeverity::Trace,
        DiagnosticSeverity::Info,
        DiagnosticSeverity::Warning,
        DiagnosticSeverity::Error,
        DiagnosticSeverity::Critical
    };
    constexpr std::string_view expectedLevels[] = {
        "[TRACE]", "[INFO]", "[WARNING]", "[ERROR]", "[CRITICAL]"
    };

    for (std::size_t index = 0; index < 5; ++index) {
        DiagnosticEvent event{};
        event.severity = severities[index];
        event.code = DiagnosticCode::RuntimeInitializationFailed;
        event.message = "bridge severity payload";
        bridge.write(event);
    }

    const auto messages = capture->snapshot();
    if (!check(messages.size() == 5U, "all five diagnostic severities reach the logger")) {
        return false;
    }

    for (std::size_t index = 0; index < 5; ++index) {
        if (!check(contains(messages[index], expectedLevels[index]),
                   "diagnostic severity maps to the matching log level") ||
            !check(contains(messages[index], "[RUNTIME_INITIALIZATION_FAILED]"),
                   "diagnostic code is preserved in the log message") ||
            !check(contains(messages[index], "bridge severity payload"),
                   "diagnostic message is preserved in the log message")) {
            return false;
        }
    }

    DiagnosticEvent invalid{};
    invalid.severity = static_cast<DiagnosticSeverity>(255);
    invalid.message = "must not be forwarded";
    bridge.write(invalid);
    if (!check(capture->snapshot().size() == 5U,
               "invalid diagnostic severity is ignored")) {
        return false;
    }

    Logger throwingLogger{LogLevel::Trace};
    throwingLogger.addSink(std::make_shared<ThrowingSink>());
    LoggerDiagnosticSink resilientBridge{throwingLogger};
    try {
        DiagnosticEvent event{};
        event.severity = DiagnosticSeverity::Error;
        event.message = "sink failure must be contained";
        resilientBridge.write(event);
    } catch (...) {
        return check(false, "logger sink exceptions are contained by diagnostic forwarding");
    }

    return check(true, "severity bridge and sink-failure handling");
}

bool testRuntimeLifecycleReporting() {
    using namespace nexora::diagnostics;
    using namespace nexora::runtime;

    auto capture = std::make_shared<CaptureSink>();
    Runtime::logger().setMinimumLevel(nexora::logging::LogLevel::Trace);
    Runtime::logger().addSink(capture);

    auto& manager = Runtime::diagnostics();
    manager.clear();
    manager.setMinimumSeverity(DiagnosticSeverity::Trace);

    if (!check(Runtime::state() == RuntimeState::Uninitialized,
               "runtime starts uninitialized in the isolated test process") ||
        !check(Runtime::reportDiagnostic(
                   DiagnosticSeverity::Warning,
                   DiagnosticCode::RuntimeConfigurationFailed,
                   "diagnostic before runtime initialization"),
               "diagnostics can be reported before runtime initialization")) {
        return false;
    }

    if (!check(Runtime::initialize() == RuntimeResult::Success,
               "runtime initializes successfully") ||
        !check(Runtime::isInitialized(),
               "runtime reports initialized state") ||
        !check(Runtime::reportDiagnostic(
                   DiagnosticSeverity::Error,
                   DiagnosticCode::RuntimeInitializationFailed,
                   "diagnostic after runtime initialization"),
               "diagnostics can be reported after runtime initialization")) {
        return false;
    }

    const auto messages = capture->snapshot();
    if (!check(messages.size() >= 4U,
               "runtime lifecycle and diagnostics reach the configured logger") ||
        !check(contains(messages.back(), "[RUNTIME_INITIALIZATION_FAILED]"),
               "post-initialization diagnostic reaches the logger")) {
        return false;
    }

    Runtime::flushDiagnostics();
    return check(manager.totalCount() == 2U,
                 "runtime manager records pre- and post-initialization events");
}

bool testConcurrentRuntimeDiagnostics() {
    using namespace nexora::diagnostics;
    using nexora::runtime::Runtime;

    auto& manager = Runtime::diagnostics();
    manager.clear();
    manager.setMinimumSeverity(DiagnosticSeverity::Trace);

    constexpr int threadCount = 4;
    constexpr int eventsPerThread = 250;
    std::atomic<bool> finished{false};
    std::atomic<bool> reportingFailed{false};

    std::thread observer([&] {
        do {
            (void)manager.events();
            (void)manager.filteredEvents();
            (void)manager.totalCount();
            (void)manager.count(DiagnosticSeverity::Info);
            manager.setMinimumSeverity(DiagnosticSeverity::Warning);
            (void)manager.filteredEvents();
            manager.setMinimumSeverity(DiagnosticSeverity::Trace);
        } while (!finished.load(std::memory_order_acquire));
    });

    std::vector<std::thread> workers;
    workers.reserve(threadCount);
    for (int threadIndex = 0; threadIndex < threadCount; ++threadIndex) {
        workers.emplace_back([&] {
            for (int eventIndex = 0; eventIndex < eventsPerThread; ++eventIndex) {
                if (!Runtime::reportDiagnostic(
                        DiagnosticSeverity::Info,
                        DiagnosticCode::GeneralFailure,
                        "concurrent diagnostic")) {
                    reportingFailed.store(true, std::memory_order_release);
                    return;
                }
            }
        });
    }

    for (auto& worker : workers) {
        worker.join();
    }
    finished.store(true, std::memory_order_release);
    observer.join();

    manager.setMinimumSeverity(DiagnosticSeverity::Trace);
    const auto expected = static_cast<std::size_t>(threadCount * eventsPerThread);
    if (!check(!reportingFailed.load(std::memory_order_acquire),
               "concurrent runtime diagnostic reporting succeeds") ||
        !check(manager.totalCount() == expected,
               "all concurrent diagnostic events are recorded") ||
        !check(manager.count(DiagnosticSeverity::Info) == expected,
               "severity statistics remain consistent during concurrent snapshots")) {
        return false;
    }

    Runtime::flushDiagnostics();
    return true;
}

} // namespace

int main() {
    if (!testSeverityBridge() ||
        !testRuntimeLifecycleReporting() ||
        !testConcurrentRuntimeDiagnostics()) {
        return EXIT_FAILURE;
    }

    std::cout << "[PASS] Logger severity mapping and diagnostic payload forwarding\n";
    std::cout << "[PASS] Invalid severity and throwing sink handling\n";
    std::cout << "[PASS] Runtime diagnostics before and after initialization\n";
    std::cout << "[PASS] Concurrent reporting, snapshots, filtering, and statistics\n";
    return EXIT_SUCCESS;
}
