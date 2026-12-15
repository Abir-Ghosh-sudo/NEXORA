#include <nexora/platform/platform.hpp>

#include <limits>
#include <vector>

#include <nexora/platform/platform.h>
#include <nexora/runtime/error.hpp>

namespace nexora::platform {
namespace {

[[nodiscard]]
runtime::Error makePlatformError(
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

[[nodiscard]]
runtime::Error mapStatus(nexora_status_t status) noexcept
{
    switch (status) {
        case NEXORA_STATUS_NOT_FOUND:
            return makePlatformError(
                runtime::ErrorCode::ConfigurationNotFound,
                "Requested environment variable was not found."
            );

        case NEXORA_STATUS_INVALID_ARGUMENT:
            return makePlatformError(
                runtime::ErrorCode::ConfigurationInvalid,
                "Platform API received an invalid argument."
            );

        case NEXORA_STATUS_OUT_OF_MEMORY:
        case NEXORA_STATUS_OVERFLOW:
        case NEXORA_STATUS_BUFFER_TOO_SMALL:
            return makePlatformError(
                runtime::ErrorCode::ResourceLimitExceeded,
                "Platform API could not satisfy the requested buffer size."
            );

        default:
            return makePlatformError(
                runtime::ErrorCode::PlatformOperationFailed,
                "Platform operation failed."
            );
    }
}

} // namespace

runtime::Result<SystemInfo> Platform::systemInfo()
{
    nexora_system_info_t nativeInfo{};

    const nexora_status_t status = nexora_system_info_get(&nativeInfo);
    if (status != NEXORA_STATUS_OK) {
        return runtime::Result<SystemInfo>::failure(mapStatus(status));
    }

    if (nativeInfo.operating_system_name == nullptr ||
        nativeInfo.architecture_name == nullptr ||
        nativeInfo.logical_processor_count == 0U) {
        return runtime::Result<SystemInfo>::failure(
            makePlatformError(
                runtime::ErrorCode::PlatformOperationFailed,
                "Native platform information was incomplete."
            )
        );
    }

    return runtime::Result<SystemInfo>::success(SystemInfo{
        nativeInfo.operating_system_name,
        nativeInfo.architecture_name,
        nativeInfo.logical_processor_count
    });
}

runtime::Result<std::string> Environment::get(const std::string& name)
{
    if (name.empty() || name.find('\0') != std::string::npos) {
        return runtime::Result<std::string>::failure(
            makePlatformError(
                runtime::ErrorCode::ConfigurationInvalid,
                "Environment variable name must be non-empty and cannot contain NUL."
            )
        );
    }

    std::size_t requiredSize = 0U;
    const nexora_status_t queryStatus = nexora_environment_get(
        name.c_str(),
        nullptr,
        0U,
        &requiredSize
    );

    if (queryStatus != NEXORA_STATUS_BUFFER_TOO_SMALL &&
        queryStatus != NEXORA_STATUS_OK) {
        return runtime::Result<std::string>::failure(mapStatus(queryStatus));
    }

    if (requiredSize == 0U ||
        requiredSize > static_cast<std::size_t>(
            std::numeric_limits<std::ptrdiff_t>::max()
        )) {
        return runtime::Result<std::string>::failure(
            makePlatformError(
                runtime::ErrorCode::ResourceLimitExceeded,
                "Environment variable size is invalid or exceeds limits."
            )
        );
    }

    std::vector<char> buffer(requiredSize);
    const nexora_status_t readStatus = nexora_environment_get(
        name.c_str(),
        buffer.data(),
        buffer.size(),
        &requiredSize
    );

    if (readStatus != NEXORA_STATUS_OK) {
        return runtime::Result<std::string>::failure(mapStatus(readStatus));
    }

    return runtime::Result<std::string>::success(std::string(buffer.data()));
}

} // namespace nexora::platform
