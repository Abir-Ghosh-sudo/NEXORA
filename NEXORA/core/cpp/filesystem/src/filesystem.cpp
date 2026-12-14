#include <nexora/filesystem/filesystem.hpp>

#include <limits>
#include <string>
#include <utility>

#include <nexora/filesystem/filesystem.h>
#include <nexora/runtime/error.hpp>
#include <nexora/runtime/runtime.hpp>

namespace nexora::filesystem {
namespace {

[[nodiscard]]
runtime::Error makeFilesystemError(
    runtime::ErrorCode code,
    const char* message
) noexcept
{
    return runtime::makeError(
        code,
        runtime::ErrorCategory::Platform,
        runtime::ErrorSeverity::Error,
        message
    );
}

void logFilesystemFailure(const char* operation) noexcept
{
    try {
        runtime::Runtime::logger().error(
            std::string("Filesystem operation failed: ") + operation
        );
    } catch (...) {
        // Diagnostics must never replace the original filesystem result.
    }
}

[[nodiscard]]
runtime::Error mapStatus(nexora_status_t status) noexcept
{
    switch (status) {
        case NEXORA_STATUS_NOT_FOUND:
            return makeFilesystemError(
                runtime::ErrorCode::ConfigurationNotFound,
                "Filesystem entry was not found."
            );
        case NEXORA_STATUS_INVALID_ARGUMENT:
            return makeFilesystemError(
                runtime::ErrorCode::ConfigurationInvalid,
                "Filesystem API received an invalid path or argument."
            );
        case NEXORA_STATUS_OUT_OF_MEMORY:
        case NEXORA_STATUS_OVERFLOW:
        case NEXORA_STATUS_BUFFER_TOO_SMALL:
            return makeFilesystemError(
                runtime::ErrorCode::ResourceLimitExceeded,
                "Filesystem operation exceeded an available resource limit."
            );
        default:
            return makeFilesystemError(
                runtime::ErrorCode::PlatformOperationFailed,
                "Filesystem operation failed."
            );
    }
}

[[nodiscard]]
runtime::Result<std::string> nativePath(
    const std::filesystem::path& path
)
{
    if (path.empty()) {
        return runtime::Result<std::string>::failure(
            makeFilesystemError(
                runtime::ErrorCode::ConfigurationInvalid,
                "Filesystem path cannot be empty."
            )
        );
    }

    try {
        const std::string value = path.string();
        if (value.empty()) {
            return runtime::Result<std::string>::failure(
                makeFilesystemError(
                    runtime::ErrorCode::ConfigurationInvalid,
                    "Filesystem path conversion produced an empty path."
                )
            );
        }
        return runtime::Result<std::string>::success(value);
    } catch (...) {
        return runtime::Result<std::string>::failure(
            makeFilesystemError(
                runtime::ErrorCode::ConfigurationInvalid,
                "Filesystem path could not be converted to the native encoding."
            )
        );
    }
}

[[nodiscard]]
runtime::Result<bool> runPathOperation(
    const std::filesystem::path& path,
    nexora_status_t (*operation)(const char*),
    const char* operationName
)
{
    auto converted = nativePath(path);
    if (converted.hasError()) {
        logFilesystemFailure(operationName);
        return runtime::Result<bool>::failure(converted.error());
    }

    const nexora_status_t status = operation(converted.value().c_str());
    if (status != NEXORA_STATUS_OK) {
        logFilesystemFailure(operationName);
        return runtime::Result<bool>::failure(mapStatus(status));
    }

    return runtime::Result<bool>::success(true);
}

} // namespace

runtime::Result<std::vector<std::uint8_t>> FileSystem::readFile(
    const std::filesystem::path& path
)
{
    auto converted = nativePath(path);
    if (converted.hasError()) {
        logFilesystemFailure("read");
        return runtime::Result<std::vector<std::uint8_t>>::failure(
            converted.error()
        );
    }

    std::size_t requiredSize = 0U;
    const nexora_status_t queryStatus = nexora_fs_file_read(
        converted.value().c_str(), nullptr, 0U, &requiredSize
    );

    if (queryStatus != NEXORA_STATUS_BUFFER_TOO_SMALL &&
        queryStatus != NEXORA_STATUS_OK) {
        logFilesystemFailure("read");
        return runtime::Result<std::vector<std::uint8_t>>::failure(
            mapStatus(queryStatus)
        );
    }

    if (requiredSize > static_cast<std::size_t>(
            std::numeric_limits<std::ptrdiff_t>::max())) {
        logFilesystemFailure("read-size-limit");
        return runtime::Result<std::vector<std::uint8_t>>::failure(
            makeFilesystemError(
                runtime::ErrorCode::ResourceLimitExceeded,
                "File is too large to fit in the process address space."
            )
        );
    }

    std::vector<std::uint8_t> contents;
    try {
        contents.resize(requiredSize);
    } catch (...) {
        logFilesystemFailure("read-allocation");
        return runtime::Result<std::vector<std::uint8_t>>::failure(
            makeFilesystemError(
                runtime::ErrorCode::ResourceLimitExceeded,
                "Memory allocation failed while reading the file."
            )
        );
    }

    const nexora_status_t readStatus = nexora_fs_file_read(
        converted.value().c_str(),
        contents.empty() ? nullptr : contents.data(),
        contents.size(),
        &requiredSize
    );

    if (readStatus != NEXORA_STATUS_OK ||
        requiredSize != contents.size()) {
        logFilesystemFailure("read-changed-during-operation");
        return runtime::Result<std::vector<std::uint8_t>>::failure(
            makeFilesystemError(
                runtime::ErrorCode::PlatformOperationFailed,
                "File changed while it was being read; no partial result was returned."
            )
        );
    }

    return runtime::Result<std::vector<std::uint8_t>>::success(
        std::move(contents)
    );
}

runtime::Result<bool> FileSystem::writeFile(
    const std::filesystem::path& path,
    const std::vector<std::uint8_t>& contents
)
{
    auto converted = nativePath(path);
    if (converted.hasError()) {
        logFilesystemFailure("write");
        return runtime::Result<bool>::failure(converted.error());
    }

    const nexora_status_t status = nexora_fs_file_write(
        converted.value().c_str(),
        contents.empty() ? nullptr : contents.data(),
        contents.size()
    );

    if (status != NEXORA_STATUS_OK) {
        logFilesystemFailure("write");
        return runtime::Result<bool>::failure(mapStatus(status));
    }
    return runtime::Result<bool>::success(true);
}

runtime::Result<Metadata> FileSystem::metadata(
    const std::filesystem::path& path
)
{
    auto converted = nativePath(path);
    if (converted.hasError()) {
        logFilesystemFailure("metadata");
        return runtime::Result<Metadata>::failure(converted.error());
    }

    nexora_fs_metadata_t nativeMetadata{};
    const nexora_status_t status = nexora_fs_metadata_get(
        converted.value().c_str(), &nativeMetadata
    );
    if (status != NEXORA_STATUS_OK) {
        logFilesystemFailure("metadata");
        return runtime::Result<Metadata>::failure(mapStatus(status));
    }

    EntryType type = EntryType::Other;
    if (nativeMetadata.type == NEXORA_FS_ENTRY_REGULAR_FILE) {
        type = EntryType::RegularFile;
    } else if (nativeMetadata.type == NEXORA_FS_ENTRY_DIRECTORY) {
        type = EntryType::Directory;
    }

    return runtime::Result<Metadata>::success(Metadata{
        nativeMetadata.size_bytes,
        nativeMetadata.modified_time_unix_seconds,
        type
    });
}

runtime::Result<bool> FileSystem::createDirectory(
    const std::filesystem::path& path
)
{
    return runPathOperation(path, nexora_fs_directory_create, "create-directory");
}

runtime::Result<bool> FileSystem::removeDirectory(
    const std::filesystem::path& path
)
{
    return runPathOperation(path, nexora_fs_directory_remove, "remove-directory");
}

runtime::Result<bool> FileSystem::removeFile(
    const std::filesystem::path& path
)
{
    return runPathOperation(path, nexora_fs_file_remove, "remove-file");
}

} // namespace nexora::filesystem
