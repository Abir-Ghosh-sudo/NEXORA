#pragma once

#include <atomic>
#include <cstdint>

#include <nexora/logging/logger.hpp>

namespace nexora::runtime {

/**
 * @brief Runtime lifecycle states.
 */
enum class RuntimeState : std::uint8_t {
    Uninitialized = 0,
    Initializing,
    Initialized,
    Stopping,
    Stopped,
    Failed
};

enum class RuntimeResult : std::uint8_t {
    Success = 0,
    AlreadyInitialized,
    InvalidState,
    InitializationFailed
};

enum class ShutdownResult : std::uint8_t {
    Success = 0,
    AlreadyStopped,
    InvalidState
};

/**
 * @brief Main NEXORA Runtime lifecycle and logging interface.
 *
 * Runtime owns the process-wide logger. Applications may attach additional
 * sinks after initialization through Runtime::logger().
 */
class Runtime final {
public:
    Runtime() = delete;
    Runtime(const Runtime&) = delete;
    Runtime& operator=(const Runtime&) = delete;

    [[nodiscard]] static RuntimeResult initialize() noexcept;
    [[nodiscard]] static ShutdownResult shutdown() noexcept;
    [[nodiscard]] static RuntimeState state() noexcept;
    [[nodiscard]] static bool isInitialized() noexcept;
    [[nodiscard]] static bool hasFailed() noexcept;

    /**
     * @brief Returns the process-wide NEXORA logger.
     *
     * The logger is available before initialization so applications can
     * register sinks before Runtime::initialize() is called.
     */
    [[nodiscard]] static logging::Logger& logger() noexcept;

private:
    static std::atomic<RuntimeState> state_;
    static logging::Logger logger_;
};

} // namespace nexora::runtime
