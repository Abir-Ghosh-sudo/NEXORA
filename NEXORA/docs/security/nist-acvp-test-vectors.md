# NIST ACVP sample-vector tests

NEXORA includes two reproducible known-answer regression tests sourced from the NIST ACVP-Server sample vector corpus:

- ML-KEM / encapDecap / FIPS203, ML-KEM-768, test case 86: expanded decapsulation key + ciphertext -> expected shared secret.
- ML-DSA / sigVer / FIPS204, ML-DSA-65, test case 136: public key + message + signature -> valid verification.

Upstream sample files:
- https://github.com/usnistgov/ACVP-Server/tree/master/gen-val/json-files/ML-KEM-encapDecap-FIPS203
- https://github.com/usnistgov/ACVP-Server/tree/master/gen-val/json-files/ML-DSA-sigVer-FIPS204

These are NIST ACVP **sample vectors**, not a complete ACVP validation campaign, CAVP certificate, or FIPS 140 validation. The tests exercise OpenSSL EVP import and operation APIs with the exact published sample values. Keep the upstream vector IDs and provenance attached to these fixtures.
