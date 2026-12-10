#include <nexora/cryptography/openssl_kem.hpp>
#include <algorithm>
#include <cassert>
#include <iostream>
int main() {
 using namespace nexora::security::cryptography;
 auto keys=OpenSslKem::generateMlKem768();
 assert(keys.hasValue() && keys.value().privateKey);
 auto encapsulated=OpenSslKem::encapsulateMlKem768(keys.value().privateKey);
 assert(encapsulated.hasValue());
 assert(!encapsulated.value().ciphertext.empty());
 assert(!encapsulated.value().sharedSecret.empty());
 auto recovered=OpenSslKem::decapsulateMlKem768(
     keys.value().privateKey,encapsulated.value().ciphertext);
 assert(recovered.hasValue());
 const auto lhs=recovered.value().view();
 const auto rhs=encapsulated.value().sharedSecret.view();
 assert(lhs.size()==rhs.size());
 assert(std::equal(lhs.begin(),lhs.end(),rhs.begin()));

 // A corrupted ML-KEM ciphertext must never recover the original secret.
 auto corrupted=encapsulated.value().ciphertext;
 corrupted.front()^=0x01U;
 auto rejected=OpenSslKem::decapsulateMlKem768(keys.value().privateKey,corrupted);
 if(rejected.hasValue()) {
     const auto alteredSecret=rejected.value().view();
     assert(alteredSecret.size()!=rhs.size() ||
            !std::equal(alteredSecret.begin(),alteredSecret.end(),rhs.begin()));
 } else {
     assert(rejected.hasError());
 }
 assert(OpenSslKem::encapsulateMlKem768({}).hasError());
 assert(OpenSslKem::decapsulateMlKem768(keys.value().privateKey,{}).hasError());
 std::vector<std::uint8_t> oversized(65537U,0U);
 assert(OpenSslKem::decapsulateMlKem768(keys.value().privateKey,oversized).hasError());
 std::cout<<"ML-KEM-768 round-trip, ciphertext integrity and bounds tests passed.\n";
 return 0;
}
