#include <nexora/cryptography/openssl_provider.hpp>
#include <cassert>
#include <iostream>
int main() {
    using nexora::security::cryptography::OpenSslProvider;
    OpenSslProvider provider;
    assert(OpenSslProvider::runtimeVersionSupported());
    assert(provider.info().id == "openssl.default");
    assert(!provider.info().version.empty());
    // Runtime capability discovery is reported, not assumed from the build version.
    if (provider.supportsHybridTlsGroup()) {
        assert(provider.supports(nexora::security::cryptography::Algorithm::MlKem768));
        assert(provider.supports(nexora::security::cryptography::Algorithm::X25519));
    }
    std::cout << "OpenSSL provider capability tests passed.\n";
    return 0;
}
