#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

#include <nexora/runtime/result.hpp>

namespace nexora::filesystem {

/**
 * Root-relative filesystem access.
 *
 * On POSIX, readFile traverses from a retained root directory descriptor,
 * opening each component with O_NOFOLLOW. This prevents symlink traversal
 * during the operation. Windows currently exposes path-policy resolution
 * only; handle-relative hardened reads are not implemented there yet.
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
    const std::filesystem::path& root() const noexcept;

private:
    explicit SandboxRoot(std::filesystem::path canonicalRoot, int rootHandle);

    std::filesystem::path root_;
    int rootHandle_{-1};
};

} // namespace nexora::filesystem
