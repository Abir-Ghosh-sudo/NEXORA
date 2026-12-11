#pragma once
#ifndef NEXORA_ENABLE_OPENSSL_PROVIDER
#error "OpenSSL signatures require NEXORA_ENABLE_OPENSSL_PROVIDER."
#endif
#include <cstdint>
#include <vector>
#include <nexora/cryptography/openssl_kem.hpp>
namespace nexora::security::cryptography {
struct MlDsaKeyPair final { OpenSslPKey publicKey; OpenSslPKey privateKey; };
class OpenSslSignature final {
public:
    [[nodiscard]] static runtime::Result<MlDsaKeyPair> generateMlDsa65();
    [[nodiscard]] static runtime::Result<std::vector<std::uint8_t>> signMlDsa65(
        const OpenSslPKey& privateKey, const std::vector<std::uint8_t>& message);
    [[nodiscard]] static runtime::Result<bool> verifyMlDsa65(
        const OpenSslPKey& publicKey, const std::vector<std::uint8_t>& message,
        const std::vector<std::uint8_t>& signature);
};
} // namespace nexora::security::cryptography
