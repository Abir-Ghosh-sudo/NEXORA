# Cryptography Provider Support Matrix

This matrix records upstream library capability and the current NEXORA integration state. A capability probe is not equivalent to a completed security review or production readiness.

| Capability | OpenSSL 3.5.10 baseline | NEXORA status |
|---|---|---|
| ML-KEM-768 | Native default provider | EVP keygen, encapsulation, decapsulation and ACVP sample KAT tests implemented; CI verification pending |
| ML-DSA-65 | Native default provider | EVP keygen, sign, verify and ACVP sample KAT tests implemented; CI verification pending |
| X25519 | Native default provider | Capability probe implemented |
| X25519MLKEM768 TLS group | TLS 1.3 hybrid group | Strict profile and end-to-end negotiation tests implemented; CI verification pending |
| ML-DSA-65 TLS authentication | TLS 1.3 signature scheme `mldsa65` | Strict profile and certificate-authentication handshake tests implemented; CI verification pending |
| AES-256-GCM | EVP cipher | Capability probe only; no public AEAD API yet |
| HKDF-SHA-384 | EVP_KDF + SHA-384 | Capability probe only; no public KDF API yet |
| SLH-DSA-SHA2-128s | Native signature algorithm | Capability probe only |
| OS-backed key storage | Platform-specific | Not implemented |
| TPM-backed keys | Platform-specific | Not implemented |
| FIPS validated deployment | Depends on exact validated module/configuration | No compliance claim |

## Provider selection

OpenSSL 3.5.10 is the initial pinned provider baseline. The runtime check rejects versions below 3.5.10. The PQC CI downloads the immutable upstream release archive and verifies its SHA-256 digest before building it.

The Open Quantum Safe oqs-provider is not selected as the production implementation for standardized algorithms when OpenSSL supplies them natively. Experimental/reference implementations must not silently replace the selected provider.

## Release gate

No feature is marked production-ready until the exact provider build, official test vectors, end-to-end protocol behavior, interoperability, lifecycle controls, and supported-platform matrix pass review. CI success alone does not imply FIPS validation.
