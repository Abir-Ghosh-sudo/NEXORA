#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

#include <nexora/runtime/result.hpp>

namespace nexora::filesystem {

/**
 * Root-relative filesystem access.
 *
 * On POSIX, read/write/remove operations traverse from a retained root
 * directory descriptor, refuse symlink components, and enforce a 64 MiB
 * per-file read/write limit. Windows currently
 * exposes path-policy resolution only; hardened handle-relative operations
 * are not implemented there yet.
 */
class SandboxRoot final {
public:
    [[nodiscard]]
    static runtime::Result<SandboxRoot> create(
        const std::filesystem::path& root
    );

    ~SandboxRoot();

    SandboxRoot(const SandboxRoot&) = delete;
    SandboxRoot& operator=(const SandboxRoot&) = delete;
    SandboxRoot(SandboxRoot&& other) noexcept;
    SandboxRoot& operator=(SandboxRoot&& other) noexcept;

    [[nodiscard]]
    runtime::Result<std::filesystem::path> resolve(
        const std::filesystem::path& relativePath
    ) const;

    [[nodiscard]]
    runtime::Result<std::vector<std::uint8_t>> readFile(
        const std::filesystem::path& relativePath
    ) const;

    [[nodiscard]]
    runtime::Result<bool> writeFile(
        const std::filesystem::path& relativePath,
        const std::vector<std::uint8_t>& contents
    ) const;

    [[nodiscard]]
    runtime::Result<bool> removeFile(
        const std::filesystem::path& relativePath
    ) const;

    [[nodiscard]]
    const std::filesystem::path& root() const noexcept;

private:
    explicit SandboxRoot(std::filesystem::path canonicalRoot, int rootHandle);

    std::filesystem::path root_;
    int rootHandle_{-1};
};

} // namespace nexora::filesystem
