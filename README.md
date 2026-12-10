# GakuLoader-API `v0.1.0` (Developer Preview)

> **开发者预览版提示（Developer Preview）**：当前版本为 **`0.1.0`**。核心插件 ABI（`v1`）保持稳定；`gakuloader.camera` 与 `gakuloader.camera-authority` 已完成跨仓原型验证，但在 `1.0.0` 前若确需调整 Preview / Experimental 契约，将同步升级受影响服务的 `abiVersion` 并发布 `0.2.0`。

**简体中文** | [English](./README.en.md) | [日本語](./README.ja.md) · [接口规范索引](./spec/README.md) | [更新日志](./CHANGELOG.md)

`GakuLoader-API` 是从 `GakuLoader` 公共插件生态中独立提取的 **MIT 许可 C11 / C++ 头文件契约仓库**，为原生插件与兼容 Loader 实现提供单一真源（Single Source of Truth）。

## 契约稳定性分层

| 层级 | 包含头文件 | 说明 |
|---|---|---|
| **Metadata** | [GakuApiVersion.h](./include/GakuApiVersion.h) | SDK 包版本宏（`0.1.0`、`GAKU_LOADER_API_PREVIEW = 1`），不替代运行时 `abiVersion` 协商 |
| **Stable (`v1`)** | [GakuPlugin.h](./include/GakuPlugin.h), [GakuPluginMetadata.h](./include/GakuPluginMetadata.h), [GakuPaths.h](./include/GakuPaths.h), [GakuLanguage.h](./include/GakuLanguage.h), [GakuLifecycle.h](./include/GakuLifecycle.h), [GakuFileDrop.h](./include/GakuFileDrop.h), [GakuProcessLifetimeHooks.h](./include/GakuProcessLifetimeHooks.h) | 核心插件 ABI 与已稳定宿主扩展，保持向后二进制兼容 |
| **Developer Preview (`0.1.0`)** | [GakuCamera.h](./include/GakuCamera.h), [GakuCameraAuthority.h](./include/GakuCameraAuthority.h) | 低层相机读写 (`gakuloader.camera`) 与 Lease / Handoff 仲裁 (`gakuloader.camera-authority`) |
| **Experimental (`0.1.0`)** | [GakuSharedHooks.h](./include/GakuSharedHooks.h), [GakuRenderCoordination.h](./include/GakuRenderCoordination.h), [GakuWebPanel.h](./include/GakuWebPanel.h) | DXGI SwapChain 协作链 / 日志与输入探测，渲染角色与相机事件协同，及 WebView2 插件面板接口 |
| **Optional C++ Helper** | [GakuPaths.hpp](./include/GakuPaths.hpp) | 仅作用于插件内部的 C++ 路径辅助封装（不跨 ABI 传递 STL） |

完整清单元数据与每个头文件的 SHA256 校验值见 [manifest.json](./manifest.json)。

## 接入方式

### 1. Vendored 副本（推荐用于独立离线编译）
将所需头文件从 `include/` 复制到插件工程的 `include/`，并可通过本地脚本校验 [manifest.json](./manifest.json) 的文件列表、LF 换行与 SHA256 一致性：

```powershell
# 校验 include/ 与 manifest.json 一致性
powershell -ExecutionPolicy Bypass -File tools/verify-manifest.ps1
```

### 2. CMake (`GakuLoader::API`)
```cmake
add_subdirectory(path/to/GakuLoader-API)
target_link_libraries(my_plugin PRIVATE GakuLoader::API)
```

或使用 `cmake --install` 安装后通过 `find_package(GakuLoaderAPI 0.1 CONFIG REQUIRED)` 引入。

### 3. MSBuild (`.props`)
在 `.vcxproj` 中导入 [msbuild/GakuLoaderAPI.props](./msbuild/GakuLoaderAPI.props)，自动追加 `include/` 到包含目录。

### 4. GitHub Release ZIP
运行 `tools/package-release.ps1` 生成自包含分发压缩包 `dist/GakuLoader-API-0.1.0-preview.zip` 与 `.sha256`。

## 本地验证

```powershell
powershell -ExecutionPolicy Bypass -File tests/run_tests.ps1
```

该脚本自动检查：
- 严格 C11 (`/TC /std:c11 /W4 /WX`) 结构体大小与字段偏移 `_Static_assert`
- 严格 C++20 (`/std:c++20 /W4 /WX`) 头文件包含与 `GakuPaths.hpp` 编译兼容性
- [examples/minimal_plugin.c](./examples/minimal_plugin.c) 与 [examples/camera_provider_example.c](./examples/camera_provider_example.c) 零警告编译
- `manifest.json` 完整性校验与 CMake + CTest 构建测试

## 许可协议

本仓库全部头文件、规范与工具代码均采用 [MIT License](./LICENSE)。宿主 `GakuLoader` 本体的实现代码仍在各自仓库按其自身许可证独立维护。
