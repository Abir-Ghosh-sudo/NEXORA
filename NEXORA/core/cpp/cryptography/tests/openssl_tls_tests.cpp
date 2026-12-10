#include <nexora/cryptography/openssl_tls.hpp>
#include <cassert>
#include <iostream>
int main() {
    SSL_CTX* context=SSL_CTX_new(TLS_method());
    assert(context!=nullptr);
    auto configured=nexora::security::cryptography::OpenSslTls::requireHybridTls13(context);
    assert(configured.hasValue());
    assert(SSL_CTX_get_min_proto_version(context)==TLS1_3_VERSION);
    assert(SSL_CTX_get_max_proto_version(context)==TLS1_3_VERSION);
    auto nullResult=nexora::security::cryptography::OpenSslTls::requireHybridTls13(nullptr);
    assert(nullResult.hasError());
    SSL_CTX_free(context);
    std::cout<<"Hybrid TLS 1.3 policy tests passed.\n";
    return 0;
}
