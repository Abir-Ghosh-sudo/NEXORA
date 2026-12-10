#pragma once
#include <memory>
#include <nexora/cryptography/crypto_provider.hpp>
namespace nexora::security::cryptography {
/** OpenSSL 3.5+ adapter. Available only when NEXORA_ENABLE_OPENSSL_PROVIDER is enabled. */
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
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
} // namespace nexora::security::cryptography
