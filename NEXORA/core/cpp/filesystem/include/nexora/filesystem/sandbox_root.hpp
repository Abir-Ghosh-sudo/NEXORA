#pragma once

#include <filesystem>

#include <nexora/runtime/result.hpp>

namespace nexora::filesystem {

/**
 * Canonical-root path policy for untrusted relative paths.
 *
 * This class detects lexical traversal and existing symlink escapes during
 * resolution. It is NOT an OS-enforced sandbox: callers must not treat a
 * returned path as safe across a later open/write (TOCTOU is possible).
 * Security-sensitive I/O must use handle-relative, no-follow operations.
 */
class SandboxRoot final {
public:
    [[nodiscard]]
    static runtime::Result<SandboxRoot> create(
        const std::filesystem::path& root
    );

    [[nodiscard]]
    runtime::Result<std::filesystem::path> resolve(
        const std::filesystem::path& relativePath
    ) const;

    [[nodiscard]]
    const std::filesystem::path& root() const noexcept;

private:
    explicit SandboxRoot(std::filesystem::path canonicalRoot);

    std::filesystem::path root_;
};

} // namespace nexora::filesystem
