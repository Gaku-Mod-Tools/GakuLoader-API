# Changelog

All notable changes to `GakuLoader-API` will be documented in this file.

## [Unreleased]

## [0.3.0] - Developer Preview

### Added
- Added `GakuSwingPhysics.h` (`gakuloader.swing-physics` v1 experimental service) for cooperative two-layer coordination of `ActorAnimation.ActorAnimationSwingJobSkeleton::ProcessAnimation` across Burst and Managed entry points (Layer 1 LIFO Pose Injectors + Layer 2 Wrapper/Replacer Physics Solvers) and documented it in `spec/SWING_PHYSICS.md`.
- Added `GakuSwingPolicy.h` (`gakuloader.swing-policy` v1 experimental service) for control-plane swing physics policy arbitration (`GLOBAL | EXCLUSIVE` and disjoint `SCOPE_SLOTS` leases with `DynamicBones` `NativeList` key + opaque actor binding bytes, `onPolicyUpdated` main-thread push / thread-safe `queryEffectivePolicy` pull, and `readStats` / `publishStats` telemetry) and documented it in `spec/SWING_POLICY.md`.
- Added `GakuShadowPass.h` (`gakuloader.shadow-pass` v2 experimental service) for cooperative observer/bypass coordination on `VL.Rendering.DrawActorShadowPass::AddRenderPasses` with unconditional LIFO `onAfterAddRenderPasses` cleanup (`bypassed` flag).

### Changed
- Updated `GakuApiVersion.h`, `CMakeLists.txt`, `manifest.json` (`18` headers), and ABI layout/compatibility tests to `0.3.0`.

## [0.2.0] - Developer Preview

### Added
- Added `GakuPluginManagement.h` (`gakuloader.plugin-management` v1 preview service and `GakuPlugin_QueryRole` system-plugin export) for plugin file enumeration, enable/disable management, and out-of-process updater control.
- Appended optional `hasRevision` / `revision` fields to `GakuPluginMetadataV1` and `GakuPluginSummaryV1` in `GakuPluginMetadata.h` with `GAKU_METADATA_V1_BASE_SIZE` and `GAKU_PLUGINS_SUMMARY_V1_BASE_SIZE` backward-compatible size negotiation.
- Updated `GakuApiVersion.h`, `CMakeLists.txt`, and `manifest.json` to `0.2.0`, and bumped `GAKU_LOADER_VERSION` to `"1.2.0"`.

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
