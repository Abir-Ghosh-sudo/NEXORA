#include <nexora/cryptography/secure_bytes.hpp>
#include <openssl/crypto.h>
#include <utility>
namespace nexora::security::cryptography {
SecureBytes::~SecureBytes() { clear(); }
SecureBytes::SecureBytes(SecureBytes&& other) noexcept : bytes_(std::move(other.bytes_)) {
    other.bytes_.clear();
}
SecureBytes& SecureBytes::operator=(SecureBytes&& other) noexcept {
    if (this != &other) {
        clear();
        bytes_ = std::move(other.bytes_);
        other.bytes_.clear();
    }
    return *this;
}
void SecureBytes::clear() noexcept {
    if (!bytes_.empty()) OPENSSL_cleanse(bytes_.data(), bytes_.size());
    bytes_.clear();
    bytes_.shrink_to_fit();
}
} // namespace nexora::security::cryptography
