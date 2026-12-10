#include <nexora/cryptography/openssl_kem.hpp>
#include <algorithm>
#include <cassert>
#include <iostream>
int main() {
 using namespace nexora::security::cryptography;
 auto keys=OpenSslKem::generateMlKem768();
 assert(keys.hasValue());
 auto encapsulated=OpenSslKem::encapsulateMlKem768(keys.value().privateKey);
 assert(encapsulated.hasValue());
 auto recovered=OpenSslKem::decapsulateMlKem768(
     keys.value().privateKey,encapsulated.value().ciphertext);
 assert(recovered.hasValue());
 const auto lhs=recovered.value().view();
 const auto rhs=encapsulated.value().sharedSecret.view();
 assert(lhs.size()==rhs.size());
 assert(std::equal(lhs.begin(),lhs.end(),rhs.begin()));
 assert(OpenSslKem::decapsulateMlKem768(keys.value().privateKey,{}).hasError());
 std::vector<std::uint8_t> oversized(65537U,0U);
 assert(OpenSslKem::decapsulateMlKem768(keys.value().privateKey,oversized).hasError());
 std::cout<<"ML-KEM-768 round-trip and bounds tests passed.\n";
 return 0;
}
