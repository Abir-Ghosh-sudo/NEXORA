#include <nexora/cryptography/algorithm.hpp>
#include <cassert>
#include <iostream>
int main() {
 using namespace nexora::security::cryptography;
 assert(algorithmName(Algorithm::MlKem768) == "ML-KEM-768");
 assert(algorithmName(Algorithm::MlDsa65) == "ML-DSA-65");
 assert(algorithmName(Algorithm::Aes256Gcm) == "AES-256-GCM");
 assert(purposeOf(Algorithm::X25519) == AlgorithmPurpose::KeyEstablishment);
 assert(purposeOf(Algorithm::SlhDsa) == AlgorithmPurpose::DigitalSignature);
 assert(purposeOf(Algorithm::HkdfSha384) == AlgorithmPurpose::KeyDerivation);
 std::cout << "Cryptography algorithm tests passed.\n";
 return 0;
}
