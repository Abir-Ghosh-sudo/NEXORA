#include <nexora/cryptography/openssl_tls.hpp>
#include <cassert>
#include <iostream>
int main() {
    using nexora::security::cryptography::OpenSslTls;
    assert(OpenSslTls::requireHybridTls13(nullptr).hasError());
    SSL_CTX* context=SSL_CTX_new(TLS_method());
    assert(context!=nullptr);
    assert(SSL_CTX_get_min_proto_version(context)!=TLS1_3_VERSION);
    auto configured=OpenSslTls::requireHybridTls13(context);
    assert(configured.hasValue() && configured.value());
    assert(SSL_CTX_get_min_proto_version(context)==TLS1_3_VERSION);
    assert(SSL_CTX_get_max_proto_version(context)==TLS1_3_VERSION);
    assert(SSL_CTX_get_max_early_data(context)==0U);
    assert((SSL_CTX_get_options(context)&SSL_OP_NO_RENEGOTIATION)!=0U);
    SSL* connection=SSL_new(context);
    assert(connection!=nullptr);
    SSL_free(connection);
    SSL_CTX_free(context);
    std::cout<<"Hybrid TLS 1.3 strict-profile and null-input tests passed.\n";
    return 0;
}
