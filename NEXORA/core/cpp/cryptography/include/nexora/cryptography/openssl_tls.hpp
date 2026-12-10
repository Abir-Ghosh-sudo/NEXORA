#pragma once
#ifndef NEXORA_ENABLE_OPENSSL_PROVIDER
#error "OpenSSL TLS requires NEXORA_ENABLE_OPENSSL_PROVIDER."
#endif
#include <openssl/ssl.h>
#include <nexora/runtime/result.hpp>
namespace nexora::security::cryptography {
class OpenSslTls final {
public:
    /** Configures TLS 1.3 and only the standardized X25519MLKEM768 group. */
    [[nodiscard]] static runtime::Result<bool> requireHybridTls13(SSL_CTX* context);
};
} // namespace nexora::security::cryptography
