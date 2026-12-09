#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include <nexora/runtime/result.hpp>

namespace nexora::filesystem {

enum class EntryType : std::uint8_t {
    Other = 0,
    RegularFile,
    Directory
};

struct Metadata final {
    std::uint64_t sizeBytes{0U};
    std::int64_t modifiedTimeUnixSeconds{0};
    EntryType type{EntryType::Other};
};

/**
 * Low-level filesystem facade over the C17 implementation.
 *
 * This API operates on caller-supplied paths. It does not provide sandboxing,
 * path containment, symlink protection, or atomic writes.
 */
class FileSystem final {
public:
    FileSystem() = delete;

    [[nodiscard]]
    static runtime::Result<std::vector<std::uint8_t>> readFile(
        const std::filesystem::path& path
    );

    [[nodiscard]]
    static runtime::Result<bool> writeFile(
        const std::filesystem::path& path,
        const std::vector<std::uint8_t>& contents
    );

    [[nodiscard]]
    static runtime::Result<Metadata> metadata(
        const std::filesystem::path& path
    );

    [[nodiscard]]
    static runtime::Result<bool> createDirectory(
        const std::filesystem::path& path
    );

    [[nodiscard]]
    static runtime::Result<bool> removeDirectory(
        const std::filesystem::path& path
    );

    [[nodiscard]]
    static runtime::Result<bool> removeFile(
        const std::filesystem::path& path
    );
};

} // namespace nexora::filesystem
