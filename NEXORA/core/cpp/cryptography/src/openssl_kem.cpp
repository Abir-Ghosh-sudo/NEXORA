#include <nexora/cryptography/openssl_kem.hpp>
#include <openssl/crypto.h>
#include <openssl/core_names.h>
#include <openssl/params.h>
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
    std::size_t publicSize = 0;
    if (EVP_PKEY_get_octet_string_param(generated, OSSL_PKEY_PARAM_PUB_KEY,
            nullptr, 0U, &publicSize) != 1 ||
        publicSize == 0U || publicSize > 4096U) {
        EVP_PKEY_free(generated);
        return runtime::Result<MlKemKeyPair>::failure(kemError());
    }
    std::vector<std::uint8_t> publicBytes(publicSize);
    if (EVP_PKEY_get_octet_string_param(generated, OSSL_PKEY_PARAM_PUB_KEY,
            publicBytes.data(), publicBytes.size(), &publicSize) != 1) {
        EVP_PKEY_free(generated);
        return runtime::Result<MlKemKeyPair>::failure(kemError());
    }
    publicBytes.resize(publicSize);
    EVP_PKEY_CTX* importRaw = EVP_PKEY_CTX_new_from_name(nullptr, "ML-KEM-768", nullptr);
    if (importRaw == nullptr) {
        EVP_PKEY_free(generated);
        return runtime::Result<MlKemKeyPair>::failure(kemError());
    }
    std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)> importContext(
        importRaw, EVP_PKEY_CTX_free);
    EVP_PKEY* publicKey = nullptr;
    OSSL_PARAM publicParams[] = {
        OSSL_PARAM_construct_octet_string(OSSL_PKEY_PARAM_PUB_KEY,
            publicBytes.data(), publicBytes.size()),
        OSSL_PARAM_END
    };
    if (EVP_PKEY_fromdata_init(importContext.get()) <= 0 ||
        EVP_PKEY_fromdata(importContext.get(), &publicKey,
            EVP_PKEY_PUBLIC_KEY, publicParams) <= 0 || publicKey == nullptr) {
        EVP_PKEY_free(generated);
        EVP_PKEY_free(publicKey);
        return runtime::Result<MlKemKeyPair>::failure(kemError());
    }
    return runtime::Result<MlKemKeyPair>::success(
        MlKemKeyPair{own(publicKey), own(generated)});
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
    std::vector<std::uint8_t> secret(secretSize);
    if (EVP_PKEY_encapsulate(ctx.get(), result.ciphertext.data(), &ciphertextSize,
            secret.data(), &secretSize) <= 0) {
        OPENSSL_cleanse(secret.data(), secret.size());
        return runtime::Result<MlKemEncapsulation>::failure(kemError());
    }
    result.ciphertext.resize(ciphertextSize);
    secret.resize(secretSize);
    result.sharedSecret = SecureBytes(std::move(secret));
    return runtime::Result<MlKemEncapsulation>::success(std::move(result));
}
runtime::Result<SecureBytes> OpenSslKem::decapsulateMlKem768(
    const OpenSslPKey& recipientPrivateKey,
    const std::vector<std::uint8_t>& ciphertext) {
    if (!recipientPrivateKey || ciphertext.empty() || ciphertext.size() > 65536U)
        return runtime::Result<SecureBytes>::failure(kemError());
    EVP_PKEY_CTX* raw = EVP_PKEY_CTX_new_from_pkey(nullptr, recipientPrivateKey.get(), nullptr);
    if (!raw) return runtime::Result<SecureBytes>::failure(kemError());
    std::unique_ptr<EVP_PKEY_CTX, decltype(&EVP_PKEY_CTX_free)> ctx(raw, EVP_PKEY_CTX_free);
    std::size_t secretSize = 0;
    if (EVP_PKEY_decapsulate_init(ctx.get(), nullptr) <= 0 ||
        EVP_PKEY_decapsulate(ctx.get(), nullptr, &secretSize, ciphertext.data(), ciphertext.size()) <= 0 ||
        secretSize == 0U || secretSize > 4096U)
        return runtime::Result<SecureBytes>::failure(kemError());
    std::vector<std::uint8_t> secret(secretSize);
    if (EVP_PKEY_decapsulate(ctx.get(), secret.data(), &secretSize,
            ciphertext.data(), ciphertext.size()) <= 0) {
        OPENSSL_cleanse(secret.data(), secret.size());
        return runtime::Result<SecureBytes>::failure(kemError());
    }
    secret.resize(secretSize);
    return runtime::Result<SecureBytes>::success(SecureBytes(std::move(secret)));
}
} // namespace nexora::security::cryptography
