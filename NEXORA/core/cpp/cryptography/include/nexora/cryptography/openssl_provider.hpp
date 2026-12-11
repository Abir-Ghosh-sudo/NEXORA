#pragma once
#ifndef NEXORA_ENABLE_OPENSSL_PROVIDER
#error "OpenSslProvider requires NEXORA_ENABLE_OPENSSL_PROVIDER and OpenSSL 3.5+."
#endif
#include <memory>
#include <nexora/cryptography/crypto_provider.hpp>
namespace nexora::security::cryptography {
class OpenSslProvider final : public CryptoProvider {
public:
    OpenSslProvider();
    ~OpenSslProvider() override;
    OpenSslProvider(const OpenSslProvider&) = delete;
    OpenSslProvider& operator=(const OpenSslProvider&) = delete;
    [[nodiscard]] const ProviderInfo& info() const noexcept override;
    [[nodiscard]] bool supports(Algorithm algorithm) const noexcept override;
    [[nodiscard]] bool supportsHybridTlsGroup() const noexcept;
    [[nodiscard]] static bool runtimeVersionSupported() noexcept;
    [[nodiscard]] static bool isVersionSupported(
        unsigned int major, unsigned int minor, unsigned int patch) noexcept;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace nexora::security::cryptography
