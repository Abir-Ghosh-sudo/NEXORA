#include <nexora/cryptography/openssl_tls.hpp>
#include <openssl/err.h>
namespace nexora::security::cryptography {
runtime::Result<bool> OpenSslTls::requireHybridTls13(SSL_CTX* context) {
    if (context == nullptr)
        return runtime::Result<bool>::failure(runtime::makeError(
            runtime::ErrorCode::SecurityViolation, runtime::ErrorCategory::Security,
            runtime::ErrorSeverity::Error, "TLS context is required."));
    if (SSL_CTX_set_min_proto_version(context, TLS1_3_VERSION) != 1 ||
        SSL_CTX_set_max_proto_version(context, TLS1_3_VERSION) != 1 ||
        SSL_CTX_set1_groups_list(context, "X25519MLKEM768") != 1 ||
        SSL_CTX_set1_sigalgs_list(context, "mldsa65") != 1 ||
        SSL_CTX_set_max_early_data(context, 0U) != 1) {
        ERR_clear_error();
        return runtime::Result<bool>::failure(runtime::makeError(
            runtime::ErrorCode::SecurityViolation, runtime::ErrorCategory::Security,
            runtime::ErrorSeverity::Error,
            "Required hybrid TLS 1.3 group is unavailable; refusing fallback."));
    }
    SSL_CTX_set_options(context, SSL_OP_NO_RENEGOTIATION);
    return runtime::Result<bool>::success(true);
}
} // namespace nexora::security::cryptography
