# GakuLoader-API Agent Guidelines

Canonical single-branch (`main`) MIT-licensed C11 / C++ plugin ABI and host service contract repository under `git-work/GakuLoader-API`.

## Repository & Branch Model

- **Single branch**: `main` is the authoritative branch; SemVer tags (`vX.Y.Z`) are created on validated `main` commits.
- Do not rewrite shared history on `main`, and never commit build outputs under `build/`, `dist/`, or `out/`.

## Single Source of Truth & Downstream Sync

- `include/` and [manifest.json](manifest.json) together form the canonical single source of truth for all public C11/C++ headers.
- Every header in `include/` must use LF line endings and UTF-8 without BOM.
- **After any edit to `include/`**, run `.\tools\verify-manifest.ps1 -UpdateManifest` (or `..\sync-gakuloader-api.ps1 -UpdateManifest`) to update byte sizes and SHA256 checksums in `manifest.json` (when adding a new header, add its entry to `manifest.json` first).
- Propagate and audit downstream vendored copies (`GakuLoader`, `GakuMotion`, `GakuActors`, `GakuAudio`, `GakuAutoTools`, `ScreenshotManager`, `VideoExporter`) using:
  - `..\sync-gakuloader-api.ps1 -Check`
  - `..\sync-gakuloader-api.ps1 -Apply`

## Strict ABI Preservation Rules

Follow [spec/STABILITY_AND_VERSIONING.md](spec/STABILITY_AND_VERSIONING.md):

- **Never break binary compatibility**: Do not alter existing field offsets, struct sizes, enum values, or function signatures in frozen `v1` headers or published services without a major version bump (or, before `1.0.0`, an explicit Preview/Experimental minor bump paired with bumping the affected service's `abiVersion`).
- **Additive evolution**: Extend capabilities via new optional services or distinct versioned structs (`V2` with a new version constant) while keeping existing `v1` queries functional.
- **C11 layout discipline**: Cross-ABI structs must use fixed-width integer types (`uint32_t`, `int32_t`, `uint64_t`), start with `abiVersion` + `structSize`, and include explicit trailing `reserved` padding. Never pass `bool`, bitfields, STL containers, C++ exceptions, or `malloc`/`free` ownership across the ABI boundary.
- **Runtime negotiation**: Never gate runtime compatibility on compile-time `GakuApiVersion.h` macros; always negotiate via `abiVersion` and `structSize`.

## Verification Entrypoints

- **Manifest integrity**: `.\tools\verify-manifest.ps1` — verifies `include/` LF/no-BOM encoding, file inventory, sizes, and SHA256 checksums against `manifest.json`.
- **Full ABI & CMake test suite**: `.\tests\run_tests.ps1` — runs `verify-manifest.ps1`, MSVC C11 layout `_Static_assert` checks (`tests/c_abi_layout_test.c`, `/TC /std:c11 /W4 /WX`), C++20 compatibility checks (`tests/cpp_compat_test.cpp`, `/std:c++20 /W4 /WX`), C11 example compilation (`examples/`), and CMake `GakuLoader::API` + CTest build/install checks.
- **Release packaging check**: `.\tools\package-release.ps1` — packages self-contained release archive into `dist/`.

## Spec & Documentation Persistence

- Keep long-term contract specifications, stability rules, and API documentation in `spec/` (indexed by [spec/README.md](spec/README.md)), `docs/` (if used), [README.md](README.md), [README.en.md](README.en.md), and [CHANGELOG.md](CHANGELOG.md).
- Do not add `docs/history/` or point-in-time session handoff, audit, or scratch reports to tracked Git (store local-only notes under gitignored `DevAgents/handoffs/`).

## Safety & Scope

- Do not push to remotes, create tags, or publish releases unless explicitly authorized by the current task.
- Report exact commands executed and actual observed verification outputs.
