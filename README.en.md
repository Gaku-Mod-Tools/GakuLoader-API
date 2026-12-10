# GakuLoader-API `v0.1.0` (Developer Preview)

> **Developer Preview Notice**: This is release **`0.1.0`**. Core Plugin ABI (`v1`) contracts are stable; `gakuloader.camera` and `gakuloader.camera-authority` are validated across `GakuLoader`, `GakuMotion`, and `GakuActors` and published as Developer Preview. Before `1.0.0`, any breaking ABI change to Preview or Experimental headers will bump both the affected service's `abiVersion` and the package minor version (`0.2.0`).

[简体中文](./README.md) | **English** | [日本語](./README.ja.md) · [Specification Index](./spec/README.md) | [Changelog](./CHANGELOG.md)

`GakuLoader-API` is the standalone, **MIT-licensed C11 / C++ header contract repository** extracted from the `GakuLoader` plugin ecosystem to serve as the single source of truth for plugins and compatible loaders.

## Stability Tiers

| Tier | Headers | Notes |
|---|---|---|
| **Metadata** | [GakuApiVersion.h](./include/GakuApiVersion.h) | Compile-time package version macros (`0.1.0`, `GAKU_LOADER_API_PREVIEW = 1`); runtime negotiation still uses each service's `abiVersion` & `structSize` |
| **Stable (`v1`)** | [GakuPlugin.h](./include/GakuPlugin.h), [GakuPluginMetadata.h](./include/GakuPluginMetadata.h), [GakuPaths.h](./include/GakuPaths.h), [GakuLanguage.h](./include/GakuLanguage.h), [GakuLifecycle.h](./include/GakuLifecycle.h), [GakuFileDrop.h](./include/GakuFileDrop.h), [GakuProcessLifetimeHooks.h](./include/GakuProcessLifetimeHooks.h) | Core plugin ABI and stable host extensions |
| **Developer Preview (`0.1.0`)** | [GakuCamera.h](./include/GakuCamera.h), [GakuCameraAuthority.h](./include/GakuCameraAuthority.h) | Low-level camera access (`gakuloader.camera`) and lease/handoff arbitration (`gakuloader.camera-authority`) |
| **Experimental (`0.1.0`)** | [GakuSharedHooks.h](./include/GakuSharedHooks.h), [GakuRenderCoordination.h](./include/GakuRenderCoordination.h), [GakuWebPanel.h](./include/GakuWebPanel.h) | Cooperative DXGI SwapChain chaining / diagnostics, camera-role & SRP/Cinemachine render coordination, and WebView2 plugin panel service |
| **Optional C++ Helper** | [GakuPaths.hpp](./include/GakuPaths.hpp) | Caller-side C++ header-only wrapper (never crosses the C ABI boundary) |

Exact SHA256 checksums and service metadata for all 14 headers live in [manifest.json](./manifest.json).

## Consumption Options

### 1. Vendored Headers (Standalone Offline Builds)
Copy the headers your plugin needs from `include/` into your project's own `include/` directory, and verify [manifest.json](./manifest.json) integrity (file inventory, LF line endings, and SHA256 checksums) via:

```powershell
# Verify include/ against manifest.json
powershell -ExecutionPolicy Bypass -File tools/verify-manifest.ps1
```

### 2. CMake (`GakuLoader::API`)
```cmake
add_subdirectory(path/to/GakuLoader-API)
target_link_libraries(my_plugin PRIVATE GakuLoader::API)
```

Or install and consume via `find_package(GakuLoaderAPI 0.1 CONFIG REQUIRED)`.

### 3. MSBuild (`.props`)
Import [msbuild/GakuLoaderAPI.props](./msbuild/GakuLoaderAPI.props) in your `.vcxproj`.

### 4. Release Archive
Run `tools/package-release.ps1` to generate `dist/GakuLoader-API-0.1.0-preview.zip` and `.sha256`.

## Running Tests

```powershell
powershell -ExecutionPolicy Bypass -File tests/run_tests.ps1
```

This runs strict MSVC C11 (`/TC /std:c11 /W4 /WX`) layout assertions, C++20 (`/std:c++20 /W4 /WX`) compatibility checks, C11 compilation of `examples/`, `manifest.json` integrity validation, and CMake/CTest verification.

## License

All headers, specifications, examples, and tooling in this repository are licensed under the [MIT License](./LICENSE).
