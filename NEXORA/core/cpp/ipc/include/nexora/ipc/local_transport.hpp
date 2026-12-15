#pragma once

#include <memory>
#include <stdexcept>
#include <string>
#include "nexora/ipc/message.hpp"

namespace nexora::ipc {

class TransportError final : public std::runtime_error {
public:
    explicit TransportError(const std::string& message) : std::runtime_error(message) {}
};

class LocalIpcConnection final {
public:
    LocalIpcConnection() noexcept = default;
    ~LocalIpcConnection();
    LocalIpcConnection(const LocalIpcConnection&) = delete;
    LocalIpcConnection& operator=(const LocalIpcConnection&) = delete;
    LocalIpcConnection(LocalIpcConnection&&) noexcept;
    LocalIpcConnection& operator=(LocalIpcConnection&&) noexcept;

    void send(const Message& message);
    [[nodiscard]] Message receive();
    void close() noexcept;
    [[nodiscard]] bool isOpen() const noexcept;

private:
    struct Impl;
    explicit LocalIpcConnection(std::unique_ptr<Impl> impl) noexcept;
    std::unique_ptr<Impl> impl_;
    friend class LocalIpcServer;
    friend class LocalIpcClient;
};

/**
 * Local-only IPC server: Unix domain sockets on POSIX and named pipes on
 * Windows. POSIX socket paths are owner-only (0600); Windows pipes reject
 * remote clients. The stream carries versioned FrameCodec frames.
 */
class LocalIpcServer final {
public:
    explicit LocalIpcServer(
        std::string endpoint,
        std::size_t maxPayloadSize = 1024U * 1024U
    );
    ~LocalIpcServer();
    LocalIpcServer(const LocalIpcServer&) = delete;
    LocalIpcServer& operator=(const LocalIpcServer&) = delete;
    LocalIpcServer(LocalIpcServer&&) noexcept;
    LocalIpcServer& operator=(LocalIpcServer&&) noexcept;

    void start(int backlog = 16);
    [[nodiscard]] LocalIpcConnection accept();
    void close() noexcept;
    [[nodiscard]] bool isRunning() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class LocalIpcClient final {
public:
    [[nodiscard]] static LocalIpcConnection connect(
        const std::string& endpoint,
        std::size_t maxPayloadSize = 1024U * 1024U
    );
};

} // namespace nexora::ipc
