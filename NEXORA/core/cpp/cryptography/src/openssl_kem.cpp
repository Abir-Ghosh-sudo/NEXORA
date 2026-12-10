#include <nexora/cryptography/openssl_kem.hpp>
#include <openssl/err.h>
#include <memory>
namespace nexora::security::cryptography {
namespace {
runtime::Error kemError() {
    ERR_clear_error();
    return runtime::makeError(runtime::ErrorCode::SecurityViolation,
        runtime::ErrorCategory::Security, runtime::ErrorSeverity::Error,
        "OpenSSL ML-KEM-768 operation failed.");
}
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
        ciphertextSize == 0U || secretSize == 0U || ciphertextSize > 65536U || secretSize > 4096U)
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
} // namespace nexora::security::cryptography
