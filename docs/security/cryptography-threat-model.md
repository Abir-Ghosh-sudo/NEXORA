# Cryptography Integration Threat Model

## Assets
- Private KEM and signing keys.
- Ephemeral shared secrets and derived traffic keys.
- TLS peer identity and negotiated group.
- Provider configuration, trust roots, and key metadata.
- Signed package, plugin, and update artifacts.

## Threats and controls

| Threat | Required control |
|---|---|
| Provider substitution | Explicit provider loading policy; pinned dependency; no user-writable module search paths |
| Algorithm downgrade | Require hybrid policy; reject classical-only negotiation unless explicit scoped policy authorizes it |
| Malformed key/input | EVP parser validation, strict size bounds, negative tests |
| Private key disclosure | Opaque handles; OS vault/TPM integration; no secret logging |
| Nonce reuse | Provider-backed AEAD API with per-key nonce strategy and misuse tests |
| Signature confusion | Algorithm and context binding; canonical signed representation |
| Replay | Protocol transcript/session binding and application replay controls |
| Dependency compromise | Version pin, SBOM, provenance, vulnerability monitoring |
| Memory disclosure | Minimize secret copies; cleanse owned buffers where supported; avoid unsupported zeroization claims |
| False compliance claim | Record exact module and certificate; never infer FIPS status from algorithm availability |

## Trust boundaries
- NEXORA application code to provider-neutral API.
- Provider-neutral API to OpenSSL EVP/SSL.
- Process memory to OS credential store / TPM.
- Network peer negotiation and certificate trust.
- Build pipeline and release artifact signing.

## Out of scope
This document does not claim resistance to compromised host kernels, malicious administrators, physical attacks, side channels in unreviewed builds, or compromised provider binaries.
