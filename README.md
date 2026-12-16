# NEXORA

**The Universal AI Developer Platform & Operating System**  
*One Command. One Workspace. One AI Ecosystem.*

NEXORA is an open-source developer-platform project focused on bringing core development workflows, AI-assisted engineering, and a cohesive workspace into one extensible environment.

> **Project status:** Early development (v0.1.0). The repository currently contains the C/C++ foundation and supporting tests. The full desktop platform, AI services, and operating-system experience are planned work—not yet released features.

## Vision

NEXORA aims to provide a unified environment for:

- Project and workspace management
- Code editing, terminal, build and test workflows
- Git-aware development tools
- AI-assisted coding and agent workflows
- An extensible plugin and integration system
- A consistent desktop experience across supported platforms

The long-term OS experience is intended to build on an established Linux distribution and desktop environment. NEXORA is not currently a custom kernel or bootloader.

## Technology direction

| Area | Technology |
| --- | --- |
| Core platform | C++20 |
| Low-level/system interfaces | C17 |
| AI and automation services | Python |
| Desktop/user interface | TypeScript |
| Experimental compute | Mojo |

The technology table describes the intended architecture. Not every component is implemented yet.

## Repository layout

The CMake project currently lives in the `NEXORA/` directory.

```text
.
├── .github/
│   └── workflows/          # GitHub Actions CI
├── NEXORA/
│   ├── CMakeLists.txt      # Main CMake project
│   └── core/
│       ├── c/
│       │   ├── foundation/
│       │   ├── platform/
│       │   └── filesystem/
│       └── cpp/
│           ├── runtime/
│           ├── logging/
│           ├── diagnostics/
│           └── configuration/
├── docs/
│   └── ARCHITECTURE.md
├── .gitignore
└── README.md
```

## Requirements

- CMake 3.25 or newer
- A C17/C++20 compiler (GCC, Clang, or MSVC)
- Ninja or a supported native build tool
- Git

## Build

Run these commands from the repository root.

### Configure

```bash
cmake -S NEXORA -B NEXORA/build -DCMAKE_BUILD_TYPE=Debug -DNEXORA_BUILD_TESTS=ON
```

### Build

```bash
cmake --build NEXORA/build --parallel
```

### Run tests

```bash
ctest --test-dir NEXORA/build --output-on-failure
```

### CMake presets

The project-level presets are stored in `NEXORA/CMakePresets.json`. Run
these commands from the `NEXORA/` directory:

```bash
cd NEXORA

# Configure, build, and test Debug
cmake --preset debug
cmake --build --preset debug
ctest --preset debug

# Configure and build Release
cmake --preset release
cmake --build --preset release

# Configure and build with AddressSanitizer + UndefinedBehaviorSanitizer
cmake --preset sanitized
cmake --build --preset sanitized
ctest --preset sanitized

# Configure and build without test targets
cmake --preset production
cmake --build --preset production
```

Use `CMakeUserPresets.json` for machine-specific local overrides; it is
intentionally ignored by Git.

### Build quality controls

- Set `-DNEXORA_WARNINGS_AS_ERRORS=ON` to treat supported compiler warnings as errors.
- Set `-DNEXORA_TEST_TIMEOUT=180` to change the default CTest timeout to 180 seconds. Tests with explicit module-specific timeouts keep those overrides.
- Set `-DNEXORA_ENABLE_SANITIZERS=ON` on supported GCC/Clang toolchains to enable AddressSanitizer and UndefinedBehaviorSanitizer.

### Windows (Visual Studio)

```powershell
cmake -S NEXORA -B NEXORA/build -G "Visual Studio 18 2026" -A x64 -DNEXORA_BUILD_TESTS=ON
cmake --build NEXORA/build --config Debug
ctest --test-dir NEXORA/build -C Debug --output-on-failure
```

If your installed Visual Studio generator has a different name, list available generators with `cmake --help` and use the matching one.

## Architecture

The architecture baseline is locked and documented in [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). New modules and features must follow its technology decisions, dependency boundaries, security rules, and change-control process. Decisions that remain open must be recorded in an Architecture Decision Record before implementation is coupled to a specific choice.

## Current foundation

The native core is being developed as small, independently testable C17 and C++20 modules. Current repository modules include:

- Runtime
- Logging
- Diagnostics
- Configuration
- Events
- Threading
- Task Scheduler
- Memory Management
- IPC (versioned frame protocol foundation)
- C Foundation (status contract and dynamic byte buffer)
- C Platform (OS, architecture, processor-count and environment queries)
- C Filesystem (binary file I/O, metadata and directory operations)

The configuration module provides typed values, storage, defaults, validation, parsing/serialization interfaces, file utilities, environment access, loading, watching, schema support, and snapshots. Its JSON parser/serializer and other capabilities should be treated according to their current implementation and test coverage.

## Development principles

- Keep modules focused and independently testable.
- Prefer explicit APIs and predictable error handling.
- Maintain C17 and C++20 compatibility.
- Add tests alongside new functionality.
- Keep platform-specific code behind clear interfaces.
- Do not describe planned functionality as shipped functionality.

## Continuous integration

GitHub Actions workflows configure and build the CMake project on Ubuntu. The primary NEXORA CI workflow also runs the registered CTest suite.

## Contributing

1. Open an issue describing the bug or proposed change.
2. Keep changes scoped to a module.
3. Add or update tests for behavior changes.
4. Configure, build, and run CTest locally before opening a pull request.
5. Include compiler/platform details when reporting build failures.

## License

A license has not yet been selected for this repository. Until a license is added, do not assume that the code is available for unrestricted reuse or redistribution.

## Optional Python core bindings

When CPython 3.12+ and its development headers are available, the CMake build
also builds the optional `nexora` package. The native extension currently
exposes:

- `ByteBuffer` and `create_buffer()`, backed by C17 Foundation.
- `read_file()`, `write_file()`, and `metadata()`, backed by C17 Filesystem.
- `directory_create()`, `directory_remove()`, and `file_remove()`.

File contents are handled as bytes, preserving binary data and embedded null
bytes. Filesystem failures are translated into Python exceptions. Disable the
optional binding with `-DNEXORA_BUILD_PYTHON=OFF`; native C/C++ builds remain
available when CPython development files are not installed.

After building, try the package from the repository root:

```bash
PYTHONPATH=NEXORA/build/core/python/python python -c "from nexora import ByteBuffer, write_file, read_file; b = ByteBuffer(); b.append(b'NEXORA'); write_file('nexora.bin', bytes(b)); print(read_file('nexora.bin'))"
```
