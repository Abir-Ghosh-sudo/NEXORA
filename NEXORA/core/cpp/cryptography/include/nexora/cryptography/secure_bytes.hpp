#pragma once
#ifndef NEXORA_ENABLE_OPENSSL_PROVIDER
#error "SecureBytes currently requires the OpenSSL provider build."
#endif
#include <cstddef>
#include <cstdint>
#include <utility>
#include <span>
#include <vector>
namespace nexora::security::cryptography {
/** Move-only secret storage; destruction cleanses owned bytes with OpenSSL. */
class SecureBytes final {
public:
    SecureBytes() = default;
    explicit SecureBytes(std::vector<std::uint8_t> bytes) : bytes_(std::move(bytes)) {}
    ~SecureBytes();
    SecureBytes(const SecureBytes&) = delete;
    SecureBytes& operator=(const SecureBytes&) = delete;
    SecureBytes(SecureBytes&& other) noexcept;
    SecureBytes& operator=(SecureBytes&& other) noexcept;
    [[nodiscard]] std::span<const std::uint8_t> view() const noexcept { return bytes_; }
    [[nodiscard]] std::span<std::uint8_t> mutableView() noexcept { return bytes_; }
    [[nodiscard]] std::size_t size() const noexcept { return bytes_.size(); }
    [[nodiscard]] bool empty() const noexcept { return bytes_.empty(); }
    void clear() noexcept;
private:
    std::vector<std::uint8_t> bytes_;
};
} // namespace nexora::security::cryptography
