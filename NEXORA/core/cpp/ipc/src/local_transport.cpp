#include "nexora/ipc/local_transport.hpp"
#include "nexora/ipc/frame_codec.hpp"
#include "nexora/ipc/protocol_error.hpp"

#include <array>
#include <cerrno>
#include <cstdint>
#include <cstring>
#include <limits>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <unistd.h>
#endif

namespace nexora::ipc {
namespace {
constexpr std::size_t WireHeaderSize = FrameCodec::HeaderSize;

std::uint32_t readPayloadSize(const std::array<std::uint8_t, WireHeaderSize>& header) {
    return (static_cast<std::uint32_t>(header[16]) << 24U) |
           (static_cast<std::uint32_t>(header[17]) << 16U) |
           (static_cast<std::uint32_t>(header[18]) << 8U) |
           static_cast<std::uint32_t>(header[19]);
}

#ifdef _WIN32
std::wstring toWide(const std::string& value) {
    if (value.empty() || value.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw TransportError("IPC endpoint is empty or too long");
    }
    const int inputSize = static_cast<int>(value.size());
    const int required = MultiByteToWideChar(
        CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), inputSize, nullptr, 0
    );
    if (required <= 0) {
        throw TransportError("IPC endpoint is not valid UTF-8");
    }
    std::wstring result(static_cast<std::size_t>(required), L'\0');
    if (MultiByteToWideChar(
            CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), inputSize, result.data(), required
        ) != required) {
        throw TransportError("Failed to convert IPC endpoint to UTF-16");
    }
    return result;
}

[[noreturn]] void throwWindowsError(const char* operation) {
    const DWORD error = GetLastError();
    throw TransportError(
        std::string(operation) + " failed with Windows error " + std::to_string(error)
    );
}

HANDLE createPipe(const std::wstring& endpoint) {
    HANDLE pipe = CreateNamedPipeW(
        endpoint.c_str(),
        PIPE_ACCESS_DUPLEX,
        PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
        1, 65536, 65536, 0, nullptr
    );
    if (pipe == INVALID_HANDLE_VALUE) {
        throwWindowsError("CreateNamedPipeW");
    }
    return pipe;
}

void writeAll(HANDLE handle, const std::uint8_t* data, std::size_t size) {
    std::size_t offset = 0;
    while (offset < size) {
        const auto remaining = size - offset;
        const DWORD chunk = static_cast<DWORD>(
            remaining > static_cast<std::size_t>(std::numeric_limits<DWORD>::max())
                ? std::numeric_limits<DWORD>::max() : remaining
        );
        DWORD written = 0;
        if (!WriteFile(handle, data + offset, chunk, &written, nullptr)) {
            throwWindowsError("WriteFile");
        }
        if (written == 0) {
            throw TransportError("IPC peer closed while writing");
        }
        offset += static_cast<std::size_t>(written);
    }
}

void readAll(HANDLE handle, std::uint8_t* data, std::size_t size) {
    std::size_t offset = 0;
    while (offset < size) {
        const auto remaining = size - offset;
        const DWORD chunk = static_cast<DWORD>(
            remaining > static_cast<std::size_t>(std::numeric_limits<DWORD>::max())
                ? std::numeric_limits<DWORD>::max() : remaining
        );
        DWORD received = 0;
        if (!ReadFile(handle, data + offset, chunk, &received, nullptr)) {
            const DWORD error = GetLastError();
            if (error == ERROR_BROKEN_PIPE || error == ERROR_PIPE_NOT_CONNECTED) {
                throw TransportError("IPC peer closed the connection");
            }
            SetLastError(error);
            throwWindowsError("ReadFile");
        }
        if (received == 0) {
            throw TransportError("IPC peer closed while reading");
        }
        offset += static_cast<std::size_t>(received);
    }
}
#else
[[noreturn]] void throwPosixError(const char* operation) {
    const int error = errno;
    throw TransportError(std::string(operation) + " failed: " + std::strerror(error));
}

void setCloseOnExec(int descriptor) {
    const int flags = fcntl(descriptor, F_GETFD);
    if (flags < 0 || fcntl(descriptor, F_SETFD, flags | FD_CLOEXEC) < 0) {
        throwPosixError("fcntl(FD_CLOEXEC)");
    }
#if defined(SO_NOSIGPIPE)
    const int enabled = 1;
    if (setsockopt(descriptor, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof(enabled)) < 0) {
        throwPosixError("setsockopt(SO_NOSIGPIPE)");
    }
#endif
}

void writeAll(int descriptor, const std::uint8_t* data, std::size_t size) {
    std::size_t offset = 0;
    while (offset < size) {
#ifdef MSG_NOSIGNAL
        constexpr int flags = MSG_NOSIGNAL;
#else
        constexpr int flags = 0;
#endif
        const ssize_t written = ::send(descriptor, data + offset, size - offset, flags);
        if (written < 0) {
            if (errno == EINTR) continue;
            throwPosixError("send");
        }
        if (written == 0) throw TransportError("IPC peer closed while writing");
        offset += static_cast<std::size_t>(written);
    }
}

void readAll(int descriptor, std::uint8_t* data, std::size_t size) {
    std::size_t offset = 0;
    while (offset < size) {
        const ssize_t received = ::recv(descriptor, data + offset, size - offset, 0);
        if (received < 0) {
            if (errno == EINTR) continue;
            throwPosixError("recv");
        }
        if (received == 0) throw TransportError("IPC peer closed the connection");
        offset += static_cast<std::size_t>(received);
    }
}

sockaddr_un makeAddress(const std::string& endpoint) {
    if (endpoint.empty()) throw TransportError("IPC endpoint must not be empty");
    sockaddr_un address{};
    address.sun_family = AF_UNIX;
    if (endpoint.size() >= sizeof(address.sun_path)) {
        throw TransportError("IPC socket path is too long");
    }
    std::memcpy(address.sun_path, endpoint.c_str(), endpoint.size() + 1U);
    return address;
}

int createLocalSocket() {
    const int descriptor = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (descriptor < 0) throwPosixError("socket(AF_UNIX)");
    try {
        setCloseOnExec(descriptor);
    } catch (...) {
        (void)::close(descriptor);
        throw;
    }
    return descriptor;
}
#endif
} // namespace

struct LocalIpcConnection::Impl {
#ifdef _WIN32
    HANDLE handle{INVALID_HANDLE_VALUE};
    bool serverSide{false};
#else
    int descriptor{-1};
#endif
    std::size_t maxPayloadSize{FrameCodec::DefaultMaxPayloadSize};
    std::mutex sendMutex;
    std::mutex receiveMutex;
};

struct LocalIpcServer::Impl {
    std::string endpoint;
    std::size_t maxPayloadSize;
    bool running{false};
#ifdef _WIN32
    HANDLE pendingPipe{INVALID_HANDLE_VALUE};
#else
    int descriptor{-1};
    bool ownsSocketPath{false};
#endif
    Impl(std::string value, std::size_t limit)
        : endpoint(std::move(value)), maxPayloadSize(limit) {}
};

LocalIpcConnection::LocalIpcConnection() noexcept = default;
LocalIpcConnection::LocalIpcConnection(std::unique_ptr<Impl> impl) noexcept
    : impl_(std::move(impl)) {}
LocalIpcConnection::~LocalIpcConnection() { close(); }
LocalIpcConnection::LocalIpcConnection(LocalIpcConnection&&) noexcept = default;
LocalIpcConnection& LocalIpcConnection::operator=(LocalIpcConnection&& other) noexcept {
    if (this != &other) {
        close();
        impl_ = std::move(other.impl_);
    }
    return *this;
}

bool LocalIpcConnection::isOpen() const noexcept {
    if (!impl_) return false;
#ifdef _WIN32
    return impl_->handle != INVALID_HANDLE_VALUE;
#else
    return impl_->descriptor >= 0;
#endif
}

void LocalIpcConnection::close() noexcept {
    if (!impl_) return;
#ifdef _WIN32
    if (impl_->handle != INVALID_HANDLE_VALUE) {
        if (impl_->serverSide) (void)DisconnectNamedPipe(impl_->handle);
        (void)CloseHandle(impl_->handle);
        impl_->handle = INVALID_HANDLE_VALUE;
    }
#else
    if (impl_->descriptor >= 0) {
        (void)::shutdown(impl_->descriptor, SHUT_RDWR);
        (void)::close(impl_->descriptor);
        impl_->descriptor = -1;
    }
#endif
}

void LocalIpcConnection::send(const Message& message) {
    if (!isOpen()) throw TransportError("IPC connection is not open");
    const auto frame = FrameCodec::encode(message, impl_->maxPayloadSize);
    std::lock_guard<std::mutex> lock(impl_->sendMutex);
#ifdef _WIN32
    writeAll(impl_->handle, frame.data(), frame.size());
#else
    writeAll(impl_->descriptor, frame.data(), frame.size());
#endif
}

Message LocalIpcConnection::receive() {
    if (!isOpen()) throw TransportError("IPC connection is not open");
    std::lock_guard<std::mutex> lock(impl_->receiveMutex);
    std::array<std::uint8_t, WireHeaderSize> header{};
#ifdef _WIN32
    readAll(impl_->handle, header.data(), header.size());
#else
    readAll(impl_->descriptor, header.data(), header.size());
#endif
    const std::uint32_t payloadSize = readPayloadSize(header);
    if (static_cast<std::uint64_t>(payloadSize) >
        static_cast<std::uint64_t>(impl_->maxPayloadSize)) {
        throw ProtocolError("IPC payload exceeds configured limit");
    }
    std::vector<std::uint8_t> frame(WireHeaderSize + static_cast<std::size_t>(payloadSize));
    for (std::size_t i = 0; i < header.size(); ++i) frame[i] = header[i];
    if (payloadSize > 0U) {
#ifdef _WIN32
        readAll(impl_->handle, frame.data() + WireHeaderSize, payloadSize);
#else
        readAll(impl_->descriptor, frame.data() + WireHeaderSize, payloadSize);
#endif
    }
    return FrameCodec::decode(frame, impl_->maxPayloadSize);
}

LocalIpcServer::LocalIpcServer(std::string endpoint, std::size_t maxPayloadSize)
    : impl_(std::make_unique<Impl>(std::move(endpoint), maxPayloadSize)) {
    if (maxPayloadSize > static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max())) {
        throw TransportError("IPC payload limit exceeds the wire protocol capacity");
    }
}
LocalIpcServer::~LocalIpcServer() { close(); }
LocalIpcServer::LocalIpcServer(LocalIpcServer&&) noexcept = default;
LocalIpcServer& LocalIpcServer::operator=(LocalIpcServer&& other) noexcept {
    if (this != &other) {
        close();
        impl_ = std::move(other.impl_);
    }
    return *this;
}

void LocalIpcServer::start(int backlog) {
    if (!impl_) throw TransportError("IPC server has no implementation");
    if (impl_->running) throw TransportError("IPC server is already running");
    if (backlog <= 0) throw TransportError("IPC listen backlog must be positive");
#ifdef _WIN32
    const std::wstring endpoint = toWide(impl_->endpoint);
    impl_->pendingPipe = createPipe(endpoint);
    impl_->running = true;
#else
    const sockaddr_un address = makeAddress(impl_->endpoint);
    struct stat existing {};
    if (::lstat(impl_->endpoint.c_str(), &existing) == 0) {
        throw TransportError("IPC socket path already exists; refusing to replace it");
    }
    if (errno != ENOENT) throwPosixError("lstat");

    const int descriptor = createLocalSocket();
    if (::bind(descriptor, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) < 0) {
        const int error = errno;
        (void)::close(descriptor);
        errno = error;
        throwPosixError("bind");
    }
    impl_->ownsSocketPath = true;
    if (::chmod(impl_->endpoint.c_str(), S_IRUSR | S_IWUSR) < 0) {
        const int error = errno;
        (void)::close(descriptor);
        (void)::unlink(impl_->endpoint.c_str());
        impl_->ownsSocketPath = false;
        errno = error;
        throwPosixError("chmod(0600)");
    }
    if (::listen(descriptor, backlog) < 0) {
        const int error = errno;
        (void)::close(descriptor);
        (void)::unlink(impl_->endpoint.c_str());
        impl_->ownsSocketPath = false;
        errno = error;
        throwPosixError("listen");
    }
    impl_->descriptor = descriptor;
    impl_->running = true;
#endif
}

LocalIpcConnection LocalIpcServer::accept() {
    if (!isRunning()) throw TransportError("IPC server is not running");
    auto connection = std::make_unique<LocalIpcConnection::Impl>();
    connection->maxPayloadSize = impl_->maxPayloadSize;
#ifdef _WIN32
    if (impl_->pendingPipe == INVALID_HANDLE_VALUE) {
        impl_->pendingPipe = createPipe(toWide(impl_->endpoint));
    }
    HANDLE pipe = impl_->pendingPipe;
    const BOOL connected = ConnectNamedPipe(pipe, nullptr);
    if (!connected && GetLastError() != ERROR_PIPE_CONNECTED) {
        const DWORD error = GetLastError();
        (void)CloseHandle(pipe);
        impl_->pendingPipe = INVALID_HANDLE_VALUE;
        SetLastError(error);
        throwWindowsError("ConnectNamedPipe");
    }
    impl_->pendingPipe = INVALID_HANDLE_VALUE;
    connection->handle = pipe;
    connection->serverSide = true;
#else
    int accepted = -1;
    do {
        accepted = ::accept(impl_->descriptor, nullptr, nullptr);
    } while (accepted < 0 && errno == EINTR);
    if (accepted < 0) throwPosixError("accept");
    try {
        setCloseOnExec(accepted);
    } catch (...) {
        (void)::close(accepted);
        throw;
    }
    connection->descriptor = accepted;
#endif
    return LocalIpcConnection(std::move(connection));
}

void LocalIpcServer::close() noexcept {
    if (!impl_) return;
#ifdef _WIN32
    if (impl_->pendingPipe != INVALID_HANDLE_VALUE) {
        (void)CloseHandle(impl_->pendingPipe);
        impl_->pendingPipe = INVALID_HANDLE_VALUE;
    }
#else
    if (impl_->descriptor >= 0) {
        (void)::shutdown(impl_->descriptor, SHUT_RDWR);
        (void)::close(impl_->descriptor);
        impl_->descriptor = -1;
    }
    if (impl_->ownsSocketPath) {
        (void)::unlink(impl_->endpoint.c_str());
        impl_->ownsSocketPath = false;
    }
#endif
    impl_->running = false;
}

bool LocalIpcServer::isRunning() const noexcept {
    return impl_ && impl_->running;
}

LocalIpcConnection LocalIpcClient::connect(
    const std::string& endpoint,
    std::size_t maxPayloadSize
) {
    if (maxPayloadSize > static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max())) {
        throw TransportError("IPC payload limit exceeds the wire protocol capacity");
    }
    auto connection = std::make_unique<LocalIpcConnection::Impl>();
    connection->maxPayloadSize = maxPayloadSize;
#ifdef _WIN32
    const std::wstring pipeName = toWide(endpoint);
    if (!WaitNamedPipeW(pipeName.c_str(), 5000)) throwWindowsError("WaitNamedPipeW");
    HANDLE pipe = CreateFileW(
        pipeName.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr
    );
    if (pipe == INVALID_HANDLE_VALUE) throwWindowsError("CreateFileW");
    connection->handle = pipe;
#else
    const sockaddr_un address = makeAddress(endpoint);
    const int descriptor = createLocalSocket();
    if (::connect(descriptor, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) < 0) {
        const int error = errno;
        (void)::close(descriptor);
        errno = error;
        throwPosixError("connect");
    }
    connection->descriptor = descriptor;
#endif
    return LocalIpcConnection(std::move(connection));
}

} // namespace nexora::ipc
