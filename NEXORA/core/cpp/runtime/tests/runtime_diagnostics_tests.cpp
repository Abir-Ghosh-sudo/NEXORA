#include <atomic>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>

#include <nexora/runtime/runtime.hpp>

int main() {
    using nexora::diagnostics::DiagnosticCode;
    using nexora::diagnostics::DiagnosticSeverity;
    using nexora::runtime::Runtime;

    auto& manager = Runtime::diagnostics();
    manager.clear();

    if (!Runtime::reportDiagnostic(
            DiagnosticSeverity::Error,
            DiagnosticCode::RuntimeInitializationFailed,
            "Runtime diagnostic bridge test")) {
        std::cerr << "[FAIL] Runtime accepts a valid diagnostic\n";
        return EXIT_FAILURE;
    }

    if (manager.totalCount() != 1U ||
        manager.count(DiagnosticSeverity::Error) != 1U ||
        manager.events().size() != 1U) {
        std::cerr << "[FAIL] Diagnostic event and statistics are recorded\n";
        return EXIT_FAILURE;
    }

    manager.setMinimumSeverity(DiagnosticSeverity::Warning);
    if (manager.filteredEvents().size() != 1U) {
        std::cerr << "[FAIL] Severity filtering retains error events\n";
        return EXIT_FAILURE;
    }

    if (Runtime::reportDiagnostic(
            DiagnosticSeverity::Info,
            DiagnosticCode::Unknown,
            "")) {
        std::cerr << "[FAIL] Empty diagnostic messages are rejected\n";
        return EXIT_FAILURE;
    }

    manager.clear();
    constexpr int threadCount = 4;
    constexpr int eventsPerThread = 50;
    std::vector<std::thread> workers;
    workers.reserve(threadCount);

    for (int threadIndex = 0; threadIndex < threadCount; ++threadIndex) {
        workers.emplace_back([] {
            for (int eventIndex = 0; eventIndex < eventsPerThread; ++eventIndex) {
                const bool recorded = Runtime::reportDiagnostic(
                    DiagnosticSeverity::Info,
                    DiagnosticCode::GeneralFailure,
                    "Concurrent diagnostic"
                );
                if (!recorded) {
                    std::abort();
                }
            }
        });
    }

    for (auto& worker : workers) {
        worker.join();
    }

    Runtime::flushDiagnostics();
    if (manager.totalCount() !=
        static_cast<std::size_t>(threadCount * eventsPerThread)) {
        std::cerr << "[FAIL] Concurrent diagnostics are recorded safely\n";
        return EXIT_FAILURE;
    }

    std::cout << "[PASS] Runtime diagnostics integration\n";
    std::cout << "[PASS] Severity filtering and concurrent recording\n";
    return EXIT_SUCCESS;
}
