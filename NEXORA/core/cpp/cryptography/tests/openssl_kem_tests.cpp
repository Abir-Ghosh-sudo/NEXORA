#include <nexora/cryptography/openssl_kem.hpp>
#include <cassert>
#include <iostream>
#include <algorithm>
int main() {
 using namespace nexora::security::cryptography;
 auto keys = OpenSslKem::generateMlKem768();
 assert(keys.hasValue());
 auto encapsulated = OpenSslKem::encapsulateMlKem768(keys.value().privateKey);
 assert(encapsulated.hasValue());
 auto recovered = OpenSslKem::decapsulateMlKem768(
     keys.value().privateKey, encapsulated.value().ciphertext);
 assert(recovered.hasValue());
 assert(std::equal(recovered.value().view().begin(), recovered.value().view().end(),\n     encapsulated.value().sharedSecret.view().begin(), encapsulated.value().sharedSecret.view().end()));
 auto invalid = OpenSslKem::decapsulateMlKem768(keys.value().privateKey, {});
 assert(invalid.hasError());
 std::cout << "ML-KEM-768 round-trip tests passed.\n";
 return 0;
}
