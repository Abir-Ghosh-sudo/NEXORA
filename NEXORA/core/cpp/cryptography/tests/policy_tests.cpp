#include <nexora/cryptography/crypto_policy.hpp>
#include <cassert>
#include <iostream>
int main() {
 using namespace nexora::security::cryptography;
 const CryptoPolicy defaults{};
 assert(defaults.requireHybridKeyEstablishment);
 assert(!defaults.allowClassicalOnlyCompatibility);
 assert(defaults.validate(KeyEstablishmentProfile::HybridX25519MlKem768).hasValue());
 const auto rejected = defaults.validate(KeyEstablishmentProfile::ClassicalX25519);
 assert(rejected.hasError());
 assert(rejected.error().code == nexora::runtime::ErrorCode::SecurityViolation);
 const CryptoPolicy explicitCompatibility{false, true};
 assert(explicitCompatibility.validate(KeyEstablishmentProfile::ClassicalX25519).hasValue());
 const CryptoPolicy stillRequiresHybrid{true, true};
 assert(stillRequiresHybrid.validate(KeyEstablishmentProfile::ClassicalX25519).hasError());
 std::cout << "Cryptography policy tests passed.\n";
 return 0;
}
