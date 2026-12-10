#include <nexora/cryptography/openssl_kem.hpp>
#include <cassert>
#include <iostream>
int main() {
 using namespace nexora::security::cryptography;
 auto keys = OpenSslKem::generateMlKem768();
 assert(keys.hasValue());
 auto encapsulated = OpenSslKem::encapsulateMlKem768(keys.value().privateKey);
 assert(encapsulated.hasValue());
 auto recovered = OpenSslKem::decapsulateMlKem768(
     keys.value().privateKey, encapsulated.value().ciphertext);
 assert(recovered.hasValue());
 assert(recovered.value() == encapsulated.value().sharedSecret);
 auto invalid = OpenSslKem::decapsulateMlKem768(keys.value().privateKey, {});
 assert(invalid.hasError());
 std::cout << "ML-KEM-768 round-trip tests passed.\n";
 return 0;
}
