#include <nexora/cryptography/openssl_signature.hpp>
#include <nexora/cryptography/openssl_kem.hpp>
#include <cassert>
#include <iostream>
int main() {
 using namespace nexora::security::cryptography;
 auto keys=OpenSslSignature::generateMlDsa65();
 assert(keys.hasValue() && keys.value().publicKey && keys.value().privateKey);
 const std::vector<std::uint8_t> message{'N','E','X','O','R','A'};
 auto signature=OpenSslSignature::signMlDsa65(keys.value().privateKey,message);
 assert(signature.hasValue() && signature.value().size()==3309U);
 auto verified=OpenSslSignature::verifyMlDsa65(keys.value().publicKey,message,signature.value());
 assert(verified.hasValue() && verified.value());
 auto altered=message;
 altered[0]='X';
 auto rejected=OpenSslSignature::verifyMlDsa65(keys.value().publicKey,altered,signature.value());
 assert(rejected.hasValue() && !rejected.value());
 auto alteredSignature=signature.value();
 alteredSignature[0]^=0x01U;
 auto signatureTamper=OpenSslSignature::verifyMlDsa65(
  keys.value().publicKey,message,alteredSignature);
 assert(signatureTamper.hasValue() && !signatureTamper.value());
 auto truncatedSignature=signature.value();
 truncatedSignature.pop_back();
 auto truncatedResult=OpenSslSignature::verifyMlDsa65(
  keys.value().publicKey,message,truncatedSignature);
 assert(truncatedResult.hasError() ||
  (truncatedResult.hasValue() && !truncatedResult.value()));
 auto malformed=OpenSslSignature::verifyMlDsa65(keys.value().publicKey,message,{});
 assert(malformed.hasError());
 assert(OpenSslSignature::signMlDsa65({},message).hasError());
 assert(OpenSslSignature::signMlDsa65(keys.value().publicKey,message).hasError());
 assert(OpenSslSignature::signMlDsa65(keys.value().privateKey,{}).hasError());
 assert(OpenSslSignature::verifyMlDsa65({},message,signature.value()).hasError());
 auto kemKeys=OpenSslKem::generateMlKem768();
 assert(kemKeys.hasValue());
 assert(OpenSslSignature::signMlDsa65(kemKeys.value().privateKey,message).hasError());
 assert(OpenSslSignature::verifyMlDsa65(kemKeys.value().publicKey,message,
  signature.value()).hasError());
 assert(OpenSslSignature::signMlDsa65(keys.value().privateKey,
  std::vector<std::uint8_t>(16U*1024U*1024U+1U,0U)).hasError());
 std::cout<<"ML-DSA-65 keygen, sign, verify, tamper and input validation tests passed.\n";
 return 0;
}
