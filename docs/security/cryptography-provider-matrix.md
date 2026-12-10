# Cryptography Provider Support Matrix

This matrix records upstream library capability, not NEXORA runtime verification.

| Capability | OpenSSL 3.5 LTS | NEXORA status |
|---|---|---|
| ML-KEM-768 | Native default provider | Integration in progress |
| ML-DSA-65 | Native default provider | Integration in progress |
| X25519 | Native default provider | Integration in progress |
| X25519MLKEM768 TLS group | TLS 1.3 hybrid group | Integration in progress |
| AES-256-GCM | EVP cipher | Not yet exposed |
| HKDF-SHA-384 | EVP_KDF | Not yet exposed |
| OS-backed key storage | Platform-specific | Not implemented |
| TPM-backed keys | Platform-specific | Not implemented |
| FIPS validated deployment | Depends on exact validated module/configuration | No compliance claim |

## Provider selection

OpenSSL 3.5.x LTS is the initial provider because it includes the required standardized PQ algorithms and a native hybrid TLS key share. NEXORA requires an exact patch pin per release and supported-platform verification.

The Open Quantum Safe oqs-provider is not selected as the production implementation for standardized algorithms when OpenSSL 3.5 already supplies them natively. Experimental/reference implementations must not silently replace the selected provider.

## Release gate

No feature is marked production-ready until the exact provider build, algorithm operation, test vectors, interoperability, lifecycle controls, and supported platform matrix pass review.
