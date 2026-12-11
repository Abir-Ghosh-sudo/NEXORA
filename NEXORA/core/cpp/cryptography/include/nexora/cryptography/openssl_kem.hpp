#pragma once
#ifndef NEXORA_ENABLE_OPENSSL_PROVIDER
#error "OpenSSL KEM requires NEXORA_ENABLE_OPENSSL_PROVIDER."
#endif
#include <cstdint>
#include <memory>
#include <vector>
#include <openssl/evp.h>
#include <nexora/runtime/result.hpp>
#include <nexora/cryptography/secure_bytes.hpp>
namespace nexora::security::cryptography {
using OpenSslPKey = std::shared_ptr<EVP_PKEY>;
struct MlKemKeyPair final { OpenSslPKey publicKey; OpenSslPKey privateKey; };
struct MlKemEncapsulation final {
    std::vector<std::uint8_t> ciphertext;
    SecureBytes sharedSecret;
};
class OpenSslKem final {
public:
    [[nodiscard]] static runtime::Result<MlKemKeyPair> generateMlKem768();
    [[nodiscard]] static runtime::Result<MlKemEncapsulation> encapsulateMlKem768(
        const OpenSslPKey& recipientPublicKey);
    [[nodiscard]] static runtime::Result<SecureBytes> decapsulateMlKem768(
        const OpenSslPKey& recipientPrivateKey,
        const std::vector<std::uint8_t>& ciphertext);
};
} // namespace nexora::security::cryptography
