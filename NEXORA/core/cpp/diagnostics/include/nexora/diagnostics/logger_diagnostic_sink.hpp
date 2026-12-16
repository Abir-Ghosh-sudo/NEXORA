#pragma once

#include <string>
#include <utility>

#include <nexora/diagnostics/diagnostic_code.hpp>
#include <nexora/diagnostics/diagnostic_event.hpp>
#include <nexora/diagnostics/diagnostic_severity.hpp>
#include <nexora/diagnostics/diagnostic_sink.hpp>
#include <nexora/logging/logger.hpp>

namespace nexora::diagnostics {

/** Bridges structured diagnostics into the process logging pipeline. */
class LoggerDiagnosticSink final : public DiagnosticSink {
public:
    explicit LoggerDiagnosticSink(logging::Logger& logger) noexcept
        : logger_(logger) {}

    void write(const DiagnosticEvent& event) override {
        try {
            logging::LogLevel level = logging::LogLevel::Info;
            switch (event.severity) {
                case DiagnosticSeverity::Trace:
                    level = logging::LogLevel::Trace;
                    break;
                case DiagnosticSeverity::Info:
                    level = logging::LogLevel::Info;
                    break;
                case DiagnosticSeverity::Warning:
                    level = logging::LogLevel::Warning;
                    break;
                case DiagnosticSeverity::Error:
                    level = logging::LogLevel::Error;
                    break;
                case DiagnosticSeverity::Critical:
                    level = logging::LogLevel::Critical;
                    break;
                default:
                    return;
            }

            std::string message{"["};
            message.append(diagnosticCodeName(event.code));
            message.append("] ");
            message.append(event.message);
            logger_.log(level, std::move(message));
        } catch (...) {
            // Diagnostic forwarding is best-effort and must not escape.
        }
    }

    void flush() override {}

private:
    logging::Logger& logger_;
};

} // namespace nexora::diagnostics
