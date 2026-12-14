# ============================================================
# Core Components
# ============================================================

# Build the C17 foundation first so C++20 modules can consume
# stable C interfaces and link against the C implementation.
add_subdirectory(core/c)

# Logging is a public Runtime dependency because runtime.hpp exposes
# Runtime::logger() to C++20 consumers.
add_subdirectory(core/cpp/logging)
add_subdirectory(core/cpp/runtime)
add_subdirectory(core/cpp/diagnostics)
add_subdirectory(core/cpp/configuration)
add_subdirectory(core/cpp/events)
add_subdirectory(core/cpp/threading)
add_subdirectory(core/cpp/task_scheduler)
add_subdirectory(core/cpp/memory)
add_subdirectory(core/cpp/ipc)
add_subdirectory(core/cpp/platform)
add_subdirectory(core/cpp/filesystem)
add_subdirectory(core/cpp/cryptography)
