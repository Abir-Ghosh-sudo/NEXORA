#include <nexora/cryptography/openssl_kem.hpp>
#include <openssl/crypto.h>
#include <openssl/err.h>
#include <memory>
#include <utility>
namespace nexora::security::cryptography {
namespace {
runtime::Error kemError() {
    ERR_clear_error();
    return runtime::makeError(runtime::ErrorCode::SecurityViolation,
        runtime::ErrorCategory::Security, runtime::ErrorSeverity::Error,
        "OpenSSL ML-KEM-768 operation failed.");
}
OpenSslPKey own(EVP_PKEY* key) {
    return OpenSslPKey(key, [](EVP_PKEY* value) { EVP_PKEY_free(value); });
}
}
runtime::Result<MlKemKeyPair> OpenSslKem::generateMlKem768() {
    EVP_PKEY_CTX* raw = EVP_PKEY_CTX_new_from_name(nullptr, "ML-KEM-768", nullptr);
    if (!raw) return runtime::Result<MlKemKeyPair>::failure(kemError());
    std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)> ctx(raw, EVP_PKEY_CTX_free);
    EVP_PKEY* generated = nullptr;
    if (EVP_PKEY_keygen_init(ctx.get()) <= 0 ||
        EVP_PKEY_generate(ctx.get(), &generated) <= 0 || generated == nullptr)
        return runtime::Result<MlKemKeyPair>::failure(kemError());
    return runtime::Result<MlKemKeyPair>::success(MlKemKeyPair{own(generated)});
}
runtime::Result<MlKemEncapsulation> OpenSslKem::encapsulateMlKem768(
    const OpenSslPKey& recipientPublicKey) {
    if (!recipientPublicKey)
        return runtime::Result<MlKemEncapsulation>::failure(kemError());
    EVP_PKEY_CTX* raw = EVP_PKEY_CTX_new_from_pkey(nullptr, recipientPublicKey.get(), nullptr);
    if (!raw) return runtime::Result<MlKemEncapsulation>::failure(kemError());
    std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)> ctx(raw, EVP_PKEY_CTX_free);
    std::size_t ciphertextSize = 0;
    std::size_t secretSize = 0;
    if (EVP_PKEY_encapsulate_init(ctx.get(), nullptr) <= 0 ||
        EVP_PKEY_encapsulate(ctx.get(), nullptr, &ciphertextSize, nullptr, &secretSize) <= 0 ||
        ciphertextSize == 0U || secretSize == 0U ||
        ciphertextSize > 65536U || secretSize > 4096U)
        return runtime::Result<MlKemEncapsulation>::failure(kemError());
    MlKemEncapsulation result;
    result.ciphertext.resize(ciphertextSize);
    result.sharedSecret.resize(secretSize);
    if (EVP_PKEY_encapsulate(ctx.get(), result.ciphertext.data(), &ciphertextSize,
            result.sharedSecret.data(), &secretSize) <= 0) {
        OPENSSL_cleanse(result.sharedSecret.data(), result.sharedSecret.size());
        return runtime::Result<MlKemEncapsulation>::failure(kemError());
    }
    result.ciphertext.resize(ciphertextSize);
    result.sharedSecret.resize(secretSize);
    return runtime::Result<MlKemEncapsulation>::success(std::move(result));
}
runtime::Result<std::vector<std::uint8_t>> OpenSslKem::decapsulateMlKem768(
    const OpenSslPKey& recipientPrivateKey,
    const std::vector<std::uint8_t>& ciphertext) {
    if (!recipientPrivateKey || ciphertext.empty() || ciphertext.size() > 65536U)
        return runtime::Result<std::vector<std::uint8_t>>::failure(kemError());
    EVP_PKEY_CTX* raw = EVP_PKEY_CTX_new_from_pkey(nullptr, recipientPrivateKey.get(), nullptr);
    if (!raw) return runtime::Result<std::vector<std::uint8_t>>::failure(kemError());
    std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)> ctx(raw, EVP_PKEY_CTX_free);
    std::size_t secretSize = 0;
    if (EVP_PKEY_decapsulate_init(ctx.get(), nullptr) <= 0 ||
        EVP_PKEY_decapsulate(ctx.get(), nullptr, &secretSize, ciphertext.data(), ciphertext.size()) <= 0 ||
        secretSize == 0U || secretSize > 4096U)
        return runtime::Result<std::vector<std::uint8_t>>::failure(kemError());
    std::vector<std::uint8_t> secret(secretSize);
    if (EVP_PKEY_decapsulate(ctx.get(), secret.data(), &secretSize,
            ciphertext.data(), ciphertext.size()) <= 0) {
        OPENSSL_cleanse(secret.data(), secret.size());
        return runtime::Result<std::vector<std::uint8_t>>::failure(kemError());
    }
    secret.resize(secretSize);
    return runtime::Result<std::vector<std::uint8_t>>::success(std::move(secret));
}
} // namespace nexora::security::cryptography
