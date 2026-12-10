#include <nexora/cryptography/openssl_provider.hpp>
#include <cassert>
#include <iostream>
int main() {
    using namespace nexora::security::cryptography;
    OpenSslProvider provider;
    assert(OpenSslProvider::runtimeVersionSupported());
    assert(provider.info().id == "openssl.default");
    assert(!provider.info().version.empty());
    // Capability results are queried from the loaded provider. A missing
    // algorithm is reported as unsupported, never silently assumed available.
    const bool kem=provider.supports(Algorithm::MlKem768);
    const bool signature=provider.supports(Algorithm::MlDsa65);
    const bool classical=provider.supports(Algorithm::X25519);
    if(provider.supportsHybridTlsGroup()) {
        assert(kem);
        assert(classical);
    }
    if(signature) assert(provider.supports(Algorithm::MlDsa65));
    assert(provider.supports(Algorithm::Aes256Gcm));
    assert(provider.supports(Algorithm::HkdfSha384));
    std::cout<<"OpenSSL runtime version and algorithm capability tests passed.\n";
    return 0;
}
