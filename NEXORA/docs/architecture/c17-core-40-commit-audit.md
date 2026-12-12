# NEXORA C17 Core — Completion Audit

Audit baseline: `main` at the time this branch was created.
Scope: `NEXORA/core/c` and its root build/CI integration.

## Existing implementation (retain; do not rebuild)

- **Foundation:** shared status enum and dynamically growing byte buffer, with a small unit-test suite.
- **Filesystem:** binary file read/write, metadata, single-level directory create/remove, and file removal, with lifecycle tests.
- **Platform:** environment-variable lookup and basic OS/architecture/logical-processor information, with tests.
- **Build:** C17 is required globally; the three C libraries are separate CMake targets and are linked into the root build.
- **CI:** root build workflow configures, builds, and runs CTest; a second C/C++ workflow builds Release but does not run tests.

## Verified gaps and risks

1. The C subsystem currently exposes only three small modules; there is no allocator abstraction, string/UTF-8 layer, path API, directory enumeration, process API, or platform capability API.
2. Byte-buffer append explicitly forbids aliasing its own allocation. This is a surprising limitation for a general-purpose buffer and needs safe self-append tests/semantics.
3. Buffer invariants are not validated against malformed caller-constructed structs; API contracts around initialization, ownership, and reuse need strengthening.
4. Filesystem writes truncate the destination directly and are not atomic; durability, partial-write/error behavior, and symlink/path semantics need explicit contracts.
5. Filesystem read/write currently use stdio paths without a bounded-size policy or large-file regression coverage.
6. Directory creation is single-level only; no recursive creation, directory listing, or safe path composition API exists.
7. Error mapping is coarse: most OS errors collapse to SYSTEM_ERROR; no portable error-detail retrieval API exists.
8. Environment reads have no documented concurrency/snapshot guarantee and only test PATH; tests should not depend on host-specific environment values.
9. System information is minimal; processor-count semantics and architecture/OS detection need portability tests and clearer contracts.
10. CMake does not isolate C-specific warning policy, and MSVC C warnings/security options are less complete than GCC/Clang settings.
11. The C/C++ workflow does not run CTest, sanitizer builds, static analysis, or a Windows compiler job. The root workflow only runs on Ubuntu.
12. No fuzzing, API/ABI compatibility checks, install/export packaging, public C API documentation, or standalone C-only consumer test is present in the audited tree.
13. Tests use assert-based checks and fixed relative temporary paths; Release builds may compile assertions out, and parallel test runs can collide.
14. The C module currently has no dedicated umbrella header or explicit version/feature macros at the top-level C API boundary.

## 40-commit execution plan

Each numbered item is a separately scoped change and must include relevant tests or validation. Combine or skip an item if the audit proves it is already implemented; do not create empty commits to reach a number.

1. Harden byte-buffer invariant validation and API contract.
2. Implement safe self-append and overlap handling.
3. Add byte-buffer resize/shrink semantics.
4. Add byte-buffer detach/take ownership API.
5. Add secure-clear utility with documented non-guarantees.
6. Add allocator interface and default allocator.
7. Add allocator failure-injection tests.
8. Add owned string primitive.
9. Add string reserve/append/format-safe operations.
10. Add UTF-8 validation and boundary tests.
11. Add portable path representation and normalization contract.
12. Add path join/basename/dirname/extension helpers.
13. Add filesystem error-detail API.
14. Add bounded file-read API and large-file tests.
15. Add atomic file-write API with platform-specific implementation.
16. Add file-copy and file-move operations with explicit semantics.
17. Add recursive directory creation.
18. Add directory enumeration API.
19. Add file type/permission metadata coverage.
20. Add symlink-aware metadata and explicit link policy.
21. Add platform-specific path/environment tests.
22. Add environment set/unset APIs with ownership rules.
23. Add process environment snapshot helper.
24. Expand system information with OS version where supportable.
25. Add processor/topology capability reporting with defined fallback.
26. Add monotonic clock and sleep primitives.
27. Add platform temp-directory and unique-temp-file helpers.
28. Add portable dynamic-library loading API.
29. Add platform thread/CPU feature query boundary (without duplicating C++ threading).
30. Add C API umbrella header and version/feature macros.
31. Add C-only consumer integration target.
32. Add public header self-containment and C++ linkage compatibility tests.
33. Harden CMake C warnings and compiler-specific diagnostics.
34. Add sanitizer-enabled C-only CI job.
35. Add Windows MSVC C build/test CI job.
36. Add static analysis (clang --analyze/cppcheck where available).
37. Add fuzz targets for buffer, string, UTF-8, and path parsing.
38. Add deterministic, parallel-safe test temp fixtures and non-assert test checks.
39. Add install/export packaging and downstream find_package smoke test.
40. Final API/ABI, docs, cross-platform CI, and full C17 regression audit.

## Completion criteria

The C17 core is complete only when the agreed scope is implemented, documented, tested, and integrated. A commit count is not a substitute for correctness. Do not claim Windows/macOS support, atomicity, durability, thread safety, or security properties without platform-specific evidence.