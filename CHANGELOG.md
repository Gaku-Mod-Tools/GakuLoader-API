# Changelog

All notable changes to `GakuLoader-API` will be documented in this file.

## [0.1.0] - Developer Preview

### Added
- Extracted canonical MIT-licensed public headers into flat `include/` layout (`14` headers):
  - **Metadata**: `GakuApiVersion.h` (`0.1.0`, `GAKU_LOADER_API_PREVIEW = 1`).
  - **Stable (`v1`)**: `GakuPlugin.h`, `GakuPluginMetadata.h`, `GakuPaths.h`, `GakuLanguage.h`, `GakuLifecycle.h`, `GakuFileDrop.h`, `GakuProcessLifetimeHooks.h`.
  - **Developer Preview (`0.1.0`)**: `GakuCamera.h` (`gakuloader.camera` v1), `GakuCameraAuthority.h` (`gakuloader.camera-authority` v1).
  - **Experimental (`0.1.0`)**: `GakuSharedHooks.h` (`gakuloader.shared-hooks` v1), `GakuRenderCoordination.h` (`gakuloader.render-coordination` v1), `GakuWebPanel.h` (`<pluginId>.web-panel/v1`), with MIT SPDX and Experimental tier headers preserved without altering binary layout.
  - **Optional C++ Helper**: `GakuPaths.hpp`.
- Added `manifest.json` tracking stability tier, services, ABI versions, byte sizes, and SHA256 checksums.
- Added architecture and contract specs under `spec/` (`README.md`, `STABILITY_AND_VERSIONING.md`, `PLUGIN_ABI.md`, `CAMERA_AUTHORITY.md`).
- Added compilable C11 examples (`examples/minimal_plugin.c`, `examples/camera_provider_example.c`).
- Added strict MSVC C11 layout assertions (`tests/c_abi_layout_test.c`), C++20 compatibility test (`tests/cpp_compat_test.cpp`), and runner (`tests/run_tests.ps1`).
- Added CMake `GakuLoader::API` package support, MSBuild `msbuild/GakuLoaderAPI.props`, manifest integrity verifier (`tools/verify-manifest.ps1`), release packager (`tools/package-release.ps1`), and Windows CI workflow.
