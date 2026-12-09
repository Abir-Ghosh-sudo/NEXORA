#include <nexora/filesystem/sandbox_root.hpp>

#include <cerrno>
#include <limits>
#include <system_error>
#include <utility>

#include <nexora/runtime/error.hpp>

#ifdef _WIN32
#include <io.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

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
        if (candidatePart == candidate.end() || *rootPart != *candidatePart) {
            return false;
        }
    }
    return true;
}

[[nodiscard]]
bool validRelativePath(const std::filesystem::path& path) noexcept
{
    if (path.empty() || path.is_absolute() || path.has_root_name() ||
        path.has_root_directory()) {
        return false;
    }
    for (const auto& component : path) {
        if (component == ".." || component == "." || component.empty()) {
            return false;
        }
    }
    return true;
}

} // namespace

SandboxRoot::SandboxRoot(
    std::filesystem::path canonicalRoot,
    int rootHandle
)
    : root_(std::move(canonicalRoot)),
      rootHandle_(rootHandle)
{
}

SandboxRoot::~SandboxRoot()
{
#ifndef _WIN32
    if (rootHandle_ >= 0) {
        (void)::close(rootHandle_);
    }
#endif
}

SandboxRoot::SandboxRoot(SandboxRoot&& other) noexcept
    : root_(std::move(other.root_)),
      rootHandle_(other.rootHandle_)
{
    other.rootHandle_ = -1;
}

SandboxRoot& SandboxRoot::operator=(SandboxRoot&& other) noexcept
{
    if (this != &other) {
#ifndef _WIN32
        if (rootHandle_ >= 0) {
            (void)::close(rootHandle_);
        }
#endif
        root_ = std::move(other.root_);
        rootHandle_ = other.rootHandle_;
        other.rootHandle_ = -1;
    }
    return *this;
}

runtime::Result<SandboxRoot> SandboxRoot::create(
    const std::filesystem::path& root
)
{
    if (root.empty()) {
        return runtime::Result<SandboxRoot>::failure(
            securityError(runtime::ErrorCode::ConfigurationInvalid,
                          "Sandbox root path cannot be empty.")
        );
    }

    std::error_code error;
    const auto canonicalRoot = std::filesystem::canonical(root, error);
    if (error || !std::filesystem::is_directory(canonicalRoot, error) || error) {
        return runtime::Result<SandboxRoot>::failure(
            securityError(runtime::ErrorCode::AccessRestricted,
                          "Sandbox root must resolve to an existing directory.")
        );
    }

#ifdef _WIN32
    return runtime::Result<SandboxRoot>::success(
        SandboxRoot(canonicalRoot, -1)
    );
#else
    const int handle = ::open(
        canonicalRoot.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW
    );
    if (handle < 0) {
        return runtime::Result<SandboxRoot>::failure(
            securityError(runtime::ErrorCode::AccessRestricted,
                          "Could not securely open sandbox root directory.")
        );
    }
    return runtime::Result<SandboxRoot>::success(
        SandboxRoot(canonicalRoot, handle)
    );
#endif
}

runtime::Result<std::filesystem::path> SandboxRoot::resolve(
    const std::filesystem::path& relativePath
) const
{
    if (!validRelativePath(relativePath)) {
        return runtime::Result<std::filesystem::path>::failure(
            securityError(runtime::ErrorCode::SecurityViolation,
                          "Sandbox path must be relative and contain no dot or parent components.")
        );
    }

    std::error_code error;
    const auto candidate = std::filesystem::weakly_canonical(
        root_ / relativePath, error
    );

    if (error || !isWithinRoot(root_, candidate)) {
        return runtime::Result<std::filesystem::path>::failure(
            securityError(runtime::ErrorCode::SecurityViolation,
                          "Resolved path escapes the configured sandbox root.")
        );
    }

    return runtime::Result<std::filesystem::path>::success(candidate);
}

runtime::Result<std::vector<std::uint8_t>> SandboxRoot::readFile(
    const std::filesystem::path& relativePath
) const
{
    if (!validRelativePath(relativePath)) {
        return runtime::Result<std::vector<std::uint8_t>>::failure(
            securityError(runtime::ErrorCode::SecurityViolation,
                          "Sandbox read path must be relative and contain no dot or parent components.")
        );
    }

#ifdef _WIN32
    return runtime::Result<std::vector<std::uint8_t>>::failure(
        securityError(runtime::ErrorCode::AccessRestricted,
                      "Hardened handle-relative sandbox reads are not implemented on Windows yet.")
    );
#else
    int current = ::dup(rootHandle_);
    if (current < 0) {
        return runtime::Result<std::vector<std::uint8_t>>::failure(
            securityError(runtime::ErrorCode::AccessRestricted,
                          "Could not duplicate sandbox root handle.")
        );
    }

    auto component = relativePath.begin();
    while (component != relativePath.end()) {
        const bool finalComponent = std::next(component) == relativePath.end();
        const int flags = finalComponent
            ? (O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK)
            : (O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_DIRECTORY);

        const int next = ::openat(current, component->c_str(), flags);
        (void)::close(current);
        current = next;

        if (current < 0) {
            return runtime::Result<std::vector<std::uint8_t>>::failure(
                securityError(runtime::ErrorCode::AccessRestricted,
                              "Sandbox path component could not be opened without following symlinks.")
            );
        }
        ++component;
    }

    struct stat info {};
    if (::fstat(current, &info) != 0 || !S_ISREG(info.st_mode) ||
        info.st_size < 0 ||
        static_cast<std::uintmax_t>(info.st_size) >
            static_cast<std::uintmax_t>(std::numeric_limits<std::size_t>::max())) {
        (void)::close(current);
        return runtime::Result<std::vector<std::uint8_t>>::failure(
            securityError(runtime::ErrorCode::AccessRestricted,
                          "Sandbox read target is not a supported regular file.")
        );
    }

    std::vector<std::uint8_t> contents;
    contents.resize(static_cast<std::size_t>(info.st_size));
    std::size_t offset = 0U;
    while (offset < contents.size()) {
        const ssize_t count = ::read(
            current, contents.data() + offset, contents.size() - offset
        );
        if (count < 0 && errno == EINTR) {
            continue;
        }
        if (count <= 0) {
            (void)::close(current);
            return runtime::Result<std::vector<std::uint8_t>>::failure(
                securityError(runtime::ErrorCode::PlatformOperationFailed,
                              "Sandbox file read was interrupted or incomplete.")
            );
        }
        offset += static_cast<std::size_t>(count);
    }

    (void)::close(current);
    return runtime::Result<std::vector<std::uint8_t>>::success(
        std::move(contents)
    );
#endif
}

const std::filesystem::path& SandboxRoot::root() const noexcept
{
    return root_;
}

} // namespace nexora::filesystem
