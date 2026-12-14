#pragma once

#include <cstddef>
#include <mutex>
#include <utility>
#include <vector>

#include <nexora/diagnostics/diagnostic_collector.hpp>
#include <nexora/diagnostics/diagnostic_event.hpp>
#include <nexora/diagnostics/diagnostic_filter.hpp>
#include <nexora/diagnostics/diagnostic_severity.hpp>
#include <nexora/diagnostics/diagnostic_statistics.hpp>

namespace nexora::diagnostics {

class DiagnosticManager final {
public:

    DiagnosticManager() = default;

    DiagnosticManager(const DiagnosticManager&) = delete;
    DiagnosticManager& operator=(const DiagnosticManager&) = delete;

    void record(DiagnosticEvent event) {
        std::lock_guard<std::mutex> lock(mutex_);
        // Update statistics before moving the event into the collector.
        statistics_.record(event);
        collector_.collect(std::move(event));
    }

    [[nodiscard]]
    std::vector<DiagnosticEvent> events() const {
        return collector_.snapshot();
    }

    [[nodiscard]]
    std::vector<DiagnosticEvent> filteredEvents() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return filter_.filter(collector_.snapshot());
    }

    void setMinimumSeverity(
        DiagnosticSeverity severity
    ) noexcept {
        std::lock_guard<std::mutex> lock(mutex_);
        filter_.setMinimumSeverity(severity);
    }

    [[nodiscard]]
    std::size_t eventCount() const noexcept {
        return collector_.size();
    }

    [[nodiscard]]
    std::size_t count(
        DiagnosticSeverity severity
    ) const noexcept {
        std::lock_guard<std::mutex> lock(mutex_);
        return statistics_.count(severity);
    }

    [[nodiscard]]
    std::size_t totalCount() const noexcept {
        std::lock_guard<std::mutex> lock(mutex_);
        return statistics_.totalCount();
    }

    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        collector_.clear();
        statistics_.reset();
    }

private:

    mutable std::mutex mutex_{};
    DiagnosticCollector collector_{};
    DiagnosticFilter filter_{};
    DiagnosticStatistics statistics_{};
};

} // namespace nexora::diagnostics
