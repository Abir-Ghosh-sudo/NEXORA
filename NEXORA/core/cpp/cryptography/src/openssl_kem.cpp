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
} // namespace nexora::security::cryptography
