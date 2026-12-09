#include <nexora/filesystem/sandbox_root.hpp>

#include <system_error>

#include <nexora/runtime/error.hpp>

namespace nexora::filesystem {
namespace {

[[nodiscard]]
runtime::Error securityError(
    runtime::ErrorCode code,
    const char* message
) noexcept
{
    return runtime::makeError(
        code,
        runtime::ErrorCategory::Security,
        runtime::ErrorSeverity::Error,
        message
    );
}

[[nodiscard]]
bool isWithinRoot(
    const std::filesystem::path& root,
    const std::filesystem::path& candidate
) noexcept
{
    auto rootPart = root.begin();
    auto candidatePart = candidate.begin();

    for (; rootPart != root.end(); ++rootPart, ++candidatePart) {
        if (candidatePart == candidate.end() ||
            *rootPart != *candidatePart) {
            return false;
        }
    }
    return true;
}

} // namespace

SandboxRoot::SandboxRoot(std::filesystem::path canonicalRoot)
    : root_(std::move(canonicalRoot))
{
}

runtime::Result<SandboxRoot> SandboxRoot::create(
    const std::filesystem::path& root
)
{
    if (root.empty()) {
        return runtime::Result<SandboxRoot>::failure(
            securityError(
                runtime::ErrorCode::ConfigurationInvalid,
                "Sandbox root path cannot be empty."
            )
        );
    }

    std::error_code error;
    const auto canonicalRoot = std::filesystem::canonical(root, error);
    if (error || !std::filesystem::is_directory(canonicalRoot, error) ||
        error) {
        return runtime::Result<SandboxRoot>::failure(
            securityError(
                runtime::ErrorCode::AccessRestricted,
                "Sandbox root must resolve to an existing directory."
            )
        );
    }

    return runtime::Result<SandboxRoot>::success(
        SandboxRoot(canonicalRoot)
    );
}

runtime::Result<std::filesystem::path> SandboxRoot::resolve(
    const std::filesystem::path& relativePath
) const
{
    if (relativePath.empty() || relativePath.is_absolute() ||
        relativePath.has_root_name() || relativePath.has_root_directory()) {
        return runtime::Result<std::filesystem::path>::failure(
            securityError(
                runtime::ErrorCode::SecurityViolation,
                "Sandbox paths must be non-empty and relative."
            )
        );
    }

    for (const auto& component : relativePath) {
        if (component == "..") {
            return runtime::Result<std::filesystem::path>::failure(
                securityError(
                    runtime::ErrorCode::SecurityViolation,
                    "Parent traversal is not permitted inside the sandbox."
                )
            );
        }
    }

    std::error_code error;
    const auto candidate = std::filesystem::weakly_canonical(
        root_ / relativePath, error
    );

    if (error || !isWithinRoot(root_, candidate)) {
        return runtime::Result<std::filesystem::path>::failure(
            securityError(
                runtime::ErrorCode::SecurityViolation,
                "Resolved path escapes the configured sandbox root."
            )
        );
    }

    return runtime::Result<std::filesystem::path>::success(candidate);
}

const std::filesystem::path& SandboxRoot::root() const noexcept
{
    return root_;
}

} // namespace nexora::filesystem
