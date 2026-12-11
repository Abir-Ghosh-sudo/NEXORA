#include <nexora/cryptography/openssl_provider.hpp>
#include <nexora/cryptography/openssl_kem.hpp>
#include <nexora/cryptography/openssl_signature.hpp>
#include <cassert>
#include <iostream>
int main() {
    using namespace nexora::security::cryptography;
    OpenSslProvider provider;
    assert(OpenSslProvider::runtimeVersionSupported());
    assert(!OpenSslProvider::isVersionSupported(3U, 4U, 99U));
    assert(!OpenSslProvider::isVersionSupported(3U, 5U, 9U));
    assert(OpenSslProvider::isVersionSupported(3U, 5U, 10U));
    assert(OpenSslProvider::isVersionSupported(3U, 6U, 0U));
    assert(OpenSslProvider::isVersionSupported(4U, 0U, 0U));
    assert(provider.info().id == "openssl.default");
    assert(!provider.info().version.empty());
    assert(provider.info().version == OpenSSL_version(OPENSSL_VERSION));
    // Capability results are queried from the loaded provider. A missing
    // algorithm is reported as unsupported, never silently assumed available.
    const bool kem=provider.supports(Algorithm::MlKem768);
    const bool signature=provider.supports(Algorithm::MlDsa65);
    const bool classical=provider.supports(Algorithm::X25519);
    if(provider.supportsHybridTlsGroup()) {
        assert(kem);
        assert(classical);
    }
    if(signature) {
        assert(provider.supports(Algorithm::MlDsa65));
        auto signatureKeys=OpenSslSignature::generateMlDsa65();
        assert(signatureKeys.hasValue());
    }
    if(kem) {
        auto kemKeys=OpenSslKem::generateMlKem768();
        assert(kemKeys.hasValue());
    }
    assert(provider.supports(Algorithm::Aes256Gcm));
    assert(provider.supports(Algorithm::HkdfSha384));
    std::cout<<"OpenSSL runtime version and algorithm capability tests passed.\n";
    return 0;
}
