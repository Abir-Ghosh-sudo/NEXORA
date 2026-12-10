#include <nexora/cryptography/openssl_provider.hpp>
#include <openssl/evp.h>
#include <openssl/err.h>
#include <openssl/provider.h>
#include <openssl/opensslv.h>
#include <openssl/ssl.h>
#include <array>
#include <string>
namespace nexora::security::cryptography {
struct OpenSslProvider::Impl final {
    ProviderInfo providerInfo{"openssl.default", "OpenSSL default provider", OPENSSL_VERSION_STR};
    std::array<bool, 6> capabilities{};
    bool hybridTls{false};
    Impl() {
        OSSL_PROVIDER* defaultProvider = OSSL_PROVIDER_load(nullptr, "default");
        if (defaultProvider == nullptr) return;
        const auto probe = [](const char* name) {
            EVP_PKEY_CTX* context = EVP_PKEY_CTX_new_from_name(nullptr, name, nullptr);
            if (context == nullptr) { ERR_clear_error(); return false; }
            const bool available = EVP_PKEY_keygen_init(context) > 0;
            EVP_PKEY_CTX_free(context);
            ERR_clear_error();
            return available;
        };
        capabilities[0] = probe("X25519");
        capabilities[1] = probe("ML-KEM-768");
        capabilities[2] = probe("ML-DSA-65");
        capabilities[3] = probe("SLH-DSA-SHA2-128s");
        EVP_CIPHER* cipher = EVP_CIPHER_fetch(nullptr, "AES-256-GCM", nullptr);
        capabilities[4] = cipher != nullptr;
        if (cipher != nullptr) EVP_CIPHER_free(cipher);
        EVP_KDF* kdf = EVP_KDF_fetch(nullptr, "HKDF", nullptr);
        EVP_MD* sha384 = EVP_MD_fetch(nullptr, "SHA384", nullptr);
        capabilities[5] = kdf != nullptr && sha384 != nullptr;
        if (kdf != nullptr) EVP_KDF_free(kdf);
        if (sha384 != nullptr) EVP_MD_free(sha384);
        SSL_CTX* ssl = SSL_CTX_new(TLS_method());
        if (ssl != nullptr) {
            hybridTls = SSL_CTX_set1_groups_list(ssl, "X25519MLKEM768") == 1;
            SSL_CTX_free(ssl);
        }
        OSSL_PROVIDER_unload(defaultProvider);
    }
};
OpenSslProvider::OpenSslProvider() : impl_(std::make_unique<Impl>()) {}
OpenSslProvider::~OpenSslProvider() = default;
const ProviderInfo& OpenSslProvider::info() const noexcept { return impl_->providerInfo; }
bool OpenSslProvider::supports(Algorithm algorithm) const noexcept {
    switch (algorithm) {
        case Algorithm::X25519: return impl_->capabilities[0];
        case Algorithm::MlKem768: return impl_->capabilities[1];
        case Algorithm::MlDsa65: return impl_->capabilities[2];
        case Algorithm::SlhDsa: return impl_->capabilities[3];
        case Algorithm::Aes256Gcm: return impl_->capabilities[4];
        case Algorithm::HkdfSha384: return impl_->capabilities[5];
    }
    return false;
}
bool OpenSslProvider::supportsHybridTlsGroup() const noexcept { return impl_->hybridTls; }
bool OpenSslProvider::runtimeVersionSupported() noexcept {
    return OpenSSL_version_major() > 3 ||
        (OpenSSL_version_major() == 3 && OpenSSL_version_minor() >= 5);
}
} // namespace nexora::security::cryptography
