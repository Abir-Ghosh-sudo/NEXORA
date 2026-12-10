# ADR-0002: Initial Cryptography Provider

- **Status:** Accepted for integration; production enablement remains gated.
- **Date:** 2026-12-11

## Decision

Use OpenSSL **3.5.10 LTS patch baseline** as NEXORA's initial native cryptography provider, with a minimum supported version of 3.5.10. Pin 3.5.10 for this integration baseline; advance to newer 3.5.x security patches through reviewed dependency updates. Do not treat a floating system package as a reproducible production dependency.

OpenSSL 3.5 documents native ML-KEM-768, ML-DSA-65, X25519, AES-GCM, HKDF, and the TLS 1.3 hybrid group X25519MLKEM768. Its LTS support announcement states support through 8 April 2030.

## Integration boundaries

- Use OpenSSL EVP and SSL APIs only; do not call low-level algorithm internals or implement primitives.
- Keep OpenSSL integration optional at configure time until the project supplies and tests a supported OpenSSL 3.5+ build on every target.
- The core provider-neutral library must continue to build without OpenSSL.
- Do not silently load arbitrary third-party providers or provider modules from user-writable paths.
- Runtime capability discovery must not be represented as a security audit or FIPS validation.
- FIPS claims are prohibited unless the exact validated module, configuration, operating environment, and applicable certificate are verified.
- TLS hybrid key establishment must use OpenSSL's standardized X25519MLKEM768 group; NEXORA must not combine KEM secrets itself.

## Security controls

- Use explicit library contexts and provider loading policy.
- Check every OpenSSL return value and propagate sanitized errors.
- Avoid logging key material, input buffers, or OpenSSL error strings that may contain sensitive data.
- Keep private keys opaque and non-exportable through NEXORA's public API by default.
- Enforce bounded input/output sizes before allocation.
- Clear OpenSSL error queues at operation boundaries and do not expose provider internals to callers.

## Validation

Required before enabling by default:
- OpenSSL 3.5+ compile and runtime capability tests on Windows and Linux.
- ML-KEM-768 and ML-DSA-65 known-answer tests from authoritative NIST vectors.
- TLS 1.3 hybrid interoperability tests using X25519MLKEM768.
- Negative tests for invalid encodings, malformed keys, failed signatures, unsupported algorithms, and classical-only downgrade attempts.
- Dependency/SBOM and license review for the exact pinned patch release.

## References

- OpenSSL 3.5 final release and LTS announcement: https://openssl-library.org/post/2025-04-08-openssl-35-final-release/
- OpenSSL 3.5 default provider algorithms: https://docs.openssl.org/3.5/man7/OSSL_PROVIDER-default/
- OpenSSL TLS group configuration: https://docs.openssl.org/3.5/man3/SSL_CONF_cmd/
- NIST FIPS 203, FIPS 204, FIPS 205.
