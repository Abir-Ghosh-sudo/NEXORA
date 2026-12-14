#include <nexora/filesystem/sandbox_root.hpp>

#include <atomic>
#include <cerrno>
#include <limits>
#include <string>
#include <system_error>
#include <utility>
#include <iterator>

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

constexpr std::uintmax_t kMaxSandboxFileSize = 64U * 1024U * 1024U;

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
        if (component == ".." || component == "." || component.empty() ||
            component.native().find(char{0}) != std::string::npos) {
            return false;
        }
    }
    return true;
}

#ifndef _WIN32
struct ParentHandle final {
    ParentHandle() = default;

    int value{-1};
    std::string filename;

    ~ParentHandle()
    {
        if (value >= 0) {
            (void)::close(value);
        }
    }

    ParentHandle(const ParentHandle&) = delete;
    ParentHandle& operator=(const ParentHandle&) = delete;
    ParentHandle(ParentHandle&& other) noexcept
        : value(other.value), filename(std::move(other.filename))
    {
        other.value = -1;
    }
};

[[nodiscard]]
runtime::Result<ParentHandle> openParent(
    int rootHandle,
    const std::filesystem::path& relativePath
)
{
    int current = ::fcntl(rootHandle, F_DUPFD_CLOEXEC, 0);
    if (current < 0) {
        return runtime::Result<ParentHandle>::failure(
            securityError(runtime::ErrorCode::AccessRestricted,
                          "Could not duplicate sandbox root handle.")
        );
    }

    auto component = relativePath.begin();
    auto nextComponent = component;
    ++nextComponent;

    while (nextComponent != relativePath.end()) {
        const int next = ::openat(
            current, component->c_str(),
            O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_DIRECTORY
        );
        (void)::close(current);
        current = next;
        if (current < 0) {
            return runtime::Result<ParentHandle>::failure(
                securityError(runtime::ErrorCode::AccessRestricted,
                              "Sandbox parent component could not be opened without following symlinks.")
            );
        }
        ++component;
        ++nextComponent;
    }

    ParentHandle parent;
    parent.value = current;
    parent.filename = component->string();
    return runtime::Result<ParentHandle>::success(std::move(parent));
}
#endif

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
    struct stat rootInfo {};
    if (::fstat(handle, &rootInfo) != 0 || !S_ISDIR(rootInfo.st_mode)) {
        (void)::close(handle);
        return runtime::Result<SandboxRoot>::failure(
            securityError(runtime::ErrorCode::AccessRestricted,
                          "Opened sandbox root handle is not a directory.")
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
        securityError(runtime::ErrorCode::UnsupportedPlatform,
                      "Hardened handle-relative sandbox reads are not implemented on Windows yet.")
    );
#else
    auto parentResult = openParent(rootHandle_, relativePath);
    if (parentResult.hasError()) {
        return runtime::Result<std::vector<std::uint8_t>>::failure(parentResult.error());
    }
    auto parent = std::move(parentResult).value();
    const int file = ::openat(
        parent.value, parent.filename.c_str(),
        O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK
    );
    if (file < 0) {
        return runtime::Result<std::vector<std::uint8_t>>::failure(
            securityError(runtime::ErrorCode::AccessRestricted,
                          "Sandbox file could not be opened without following symlinks.")
        );
    }

    struct stat info {};
    if (::fstat(file, &info) != 0 || !S_ISREG(info.st_mode) ||
        info.st_size < 0 ||
        static_cast<std::uintmax_t>(info.st_size) >
            static_cast<std::uintmax_t>(std::numeric_limits<std::size_t>::max())) {
        (void)::close(file);
        return runtime::Result<std::vector<std::uint8_t>>::failure(
            securityError(runtime::ErrorCode::AccessRestricted,
                          "Sandbox read target is not a supported regular file.")
        );
    }

    if (static_cast<std::uintmax_t>(info.st_size) > kMaxSandboxFileSize) {
        (void)::close(file);
        return runtime::Result<std::vector<std::uint8_t>>::failure(
            runtime::makeError(runtime::ErrorCode::ResourceLimitExceeded,
                               runtime::ErrorCategory::Resource,
                               runtime::ErrorSeverity::Error,
                               "Sandbox file exceeds the 64 MiB read limit.")
        );
    }

    std::vector<std::uint8_t> contents;
    contents.reserve(static_cast<std::size_t>(info.st_size));
    std::uint8_t buffer[16U * 1024U]{};
    for (;;) {
        const ssize_t count = ::read(file, buffer, sizeof(buffer));
        if (count < 0 && errno == EINTR) continue;
        if (count < 0) {
            (void)::close(file);
            return runtime::Result<std::vector<std::uint8_t>>::failure(
                securityError(runtime::ErrorCode::PlatformOperationFailed,
                              "Sandbox file read failed.")
            );
        }
        if (count == 0) break;
        const auto amount = static_cast<std::size_t>(count);
        if (amount > kMaxSandboxFileSize - contents.size()) {
            (void)::close(file);
            return runtime::Result<std::vector<std::uint8_t>>::failure(
                runtime::makeError(runtime::ErrorCode::ResourceLimitExceeded,
                                   runtime::ErrorCategory::Resource,
                                   runtime::ErrorSeverity::Error,
                                   "Sandbox file grew beyond the 64 MiB read limit.")
            );
        }
        contents.insert(contents.end(), buffer, buffer + amount);
    }
    (void)::close(file);
    return runtime::Result<std::vector<std::uint8_t>>::success(std::move(contents));
#endif
}

runtime::Result<bool> SandboxRoot::writeFile(
    const std::filesystem::path& relativePath,
    const std::vector<std::uint8_t>& contents
) const
{
    if (!validRelativePath(relativePath)) {
        return runtime::Result<bool>::failure(
            securityError(runtime::ErrorCode::SecurityViolation,
                          "Sandbox write path must be relative and contain no dot or parent components.")
        );
    }
    if (static_cast<std::uintmax_t>(contents.size()) > kMaxSandboxFileSize) {
        return runtime::Result<bool>::failure(
            runtime::makeError(runtime::ErrorCode::ResourceLimitExceeded,
                               runtime::ErrorCategory::Resource,
                               runtime::ErrorSeverity::Error,
                               "Sandbox write exceeds the 64 MiB limit.")
        );
    }
#ifdef _WIN32
    return runtime::Result<bool>::failure(
        securityError(runtime::ErrorCode::UnsupportedPlatform,
                      "Hardened handle-relative sandbox writes are not implemented on Windows yet.")
    );
#else
    auto parentResult = openParent(rootHandle_, relativePath);
    if (parentResult.hasError()) {
        return runtime::Result<bool>::failure(parentResult.error());
    }
    auto parent = std::move(parentResult).value();

    static std::atomic<std::uint64_t> temporarySequence{0U};
    int file = -1;
    std::string temporaryName;

    // Create a private sibling file. O_EXCL prevents collisions and O_NOFOLLOW
    // prevents a pre-existing symlink from redirecting the temporary write.
    for (unsigned int attempt = 0U; attempt < 32U; ++attempt) {
        const auto sequence = temporarySequence.fetch_add(
            1U, std::memory_order_relaxed
        );
        temporaryName = ".nexora-tmp-" + std::to_string(::getpid()) +
            "-" + std::to_string(sequence);

        file = ::openat(
            parent.value,
            temporaryName.c_str(),
            O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC | O_NOFOLLOW,
            S_IRUSR | S_IWUSR
        );

        if (file >= 0 || errno != EEXIST) {
            break;
        }
    }

    if (file < 0) {
        return runtime::Result<bool>::failure(
            securityError(runtime::ErrorCode::AccessRestricted,
                          "Could not create a private sandbox temporary file.")
        );
    }

    bool writeSucceeded = true;
    std::size_t offset = 0U;
    while (offset < contents.size()) {
        const ssize_t count = ::write(
            file, contents.data() + offset, contents.size() - offset
        );
        if (count < 0 && errno == EINTR) continue;
        if (count <= 0) {
            writeSucceeded = false;
            break;
        }
        offset += static_cast<std::size_t>(count);
    }

    if (writeSucceeded && ::fsync(file) != 0) {
        writeSucceeded = false;
    }

    if (::close(file) != 0) {
        writeSucceeded = false;
    }

    if (!writeSucceeded) {
        (void)::unlinkat(parent.value, temporaryName.c_str(), 0);
        return runtime::Result<bool>::failure(
            securityError(runtime::ErrorCode::PlatformOperationFailed,
                          "Sandbox temporary file write did not complete.")
        );
    }

    // renameat replaces the destination directory entry atomically. It does
    // not follow a destination symlink and never truncates a hard-linked file.
    if (::renameat(
            parent.value, temporaryName.c_str(),
            parent.value, parent.filename.c_str()
        ) != 0) {
        (void)::unlinkat(parent.value, temporaryName.c_str(), 0);
        return runtime::Result<bool>::failure(
            securityError(runtime::ErrorCode::PlatformOperationFailed,
                          "Atomic sandbox file replacement failed.")
        );
    }

    if (::fsync(parent.value) != 0) {
        return runtime::Result<bool>::failure(
            securityError(runtime::ErrorCode::PlatformOperationFailed,
                          "Sandbox directory sync failed after atomic replacement.")
        );
    }

    return runtime::Result<bool>::success(true);
#endif
}

runtime::Result<bool> SandboxRoot::removeFile(
    const std::filesystem::path& relativePath
) const
{
    if (!validRelativePath(relativePath)) {
        return runtime::Result<bool>::failure(
            securityError(runtime::ErrorCode::SecurityViolation,
                          "Sandbox delete path must be relative and contain no dot or parent components.")
        );
    }
#ifdef _WIN32
    return runtime::Result<bool>::failure(
        securityError(runtime::ErrorCode::UnsupportedPlatform,
                      "Hardened handle-relative sandbox deletes are not implemented on Windows yet.")
    );
#else
    auto parentResult = openParent(rootHandle_, relativePath);
    if (parentResult.hasError()) {
        return runtime::Result<bool>::failure(parentResult.error());
    }
    auto parent = std::move(parentResult).value();
    struct stat info {};
    if (::fstatat(parent.value, parent.filename.c_str(), &info, AT_SYMLINK_NOFOLLOW) != 0 ||
        !S_ISREG(info.st_mode)) {
        return runtime::Result<bool>::failure(
            securityError(runtime::ErrorCode::AccessRestricted,
                          "Sandbox delete target must be an existing regular file, not a symlink.")
        );
    }
    if (::unlinkat(parent.value, parent.filename.c_str(), 0) != 0) {
        return runtime::Result<bool>::failure(
            securityError(runtime::ErrorCode::PlatformOperationFailed,
                          "Sandbox file deletion failed.")
        );
    }
    return runtime::Result<bool>::success(true);
#endif
}

const std::filesystem::path& SandboxRoot::root() const noexcept
{
    return root_;
}

} // namespace nexora::filesystem
