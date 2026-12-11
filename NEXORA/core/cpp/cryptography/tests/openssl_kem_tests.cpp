#include <nexora/cryptography/openssl_kem.hpp>
#include <nexora/cryptography/openssl_signature.hpp>
#include <openssl/core_names.h>
#include <algorithm>
#include <cassert>
#include <iostream>
int main() {
 using namespace nexora::security::cryptography;
 auto keys=OpenSslKem::generateMlKem768();
 assert(keys.hasValue() && keys.value().publicKey && keys.value().privateKey);
 auto encapsulated=OpenSslKem::encapsulateMlKem768(keys.value().publicKey);
 assert(encapsulated.hasValue());
 assert(encapsulated.value().ciphertext.size()==1088U);
 assert(encapsulated.value().sharedSecret.size()==32U);
 // The encapsulation API receives a public-only EVP_PKEY, never the private key.
 std::vector<std::uint8_t> exportedPrivate(2400U);
 std::size_t exportedPrivateSize=0;
 assert(EVP_PKEY_get_octet_string_param(keys.value().publicKey.get(),
     OSSL_PKEY_PARAM_PRIV_KEY,exportedPrivate.data(),exportedPrivate.size(),
     &exportedPrivateSize)!=1);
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
 // FIPS 203 ML-KEM-768 parameter sizes are fixed by the standard.
 std::size_t publicKeySize=0;
 assert(EVP_PKEY_get_octet_string_param(keys.value().publicKey.get(),
     OSSL_PKEY_PARAM_PUB_KEY,nullptr,0U,&publicKeySize)==1);
 assert(publicKeySize==1184U);

 assert(OpenSslKem::encapsulateMlKem768({}).hasError());
 assert(OpenSslKem::decapsulateMlKem768(keys.value().privateKey,{}).hasError());
 assert(OpenSslKem::decapsulateMlKem768(keys.value().publicKey,
     encapsulated.value().ciphertext).hasError());
 auto truncated=encapsulated.value().ciphertext;
 truncated.pop_back();
 assert(OpenSslKem::decapsulateMlKem768(keys.value().privateKey,truncated).hasError());
 auto signatureKeys=OpenSslSignature::generateMlDsa65();
 assert(signatureKeys.hasValue());
 assert(OpenSslKem::decapsulateMlKem768(signatureKeys.value().privateKey,
     encapsulated.value().ciphertext).hasError());
 std::vector<std::uint8_t> oversized(65537U,0U);
 assert(OpenSslKem::decapsulateMlKem768(keys.value().privateKey,oversized).hasError());
 std::cout<<"ML-KEM-768 round-trip, ciphertext integrity and bounds tests passed.\n";
 return 0;
}
