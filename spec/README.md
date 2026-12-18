# GakuLoader-API 规范目录（0.1.0 Developer Preview）

本目录定义 `GakuLoader-API` 对插件与替代 Loader 实现方公开的二进制接口规范与稳定性边界。

## 规范文档索引

- [STABILITY_AND_VERSIONING.md](./STABILITY_AND_VERSIONING.md)：稳定性分层、`0.x Developer Preview` 版本策略、结构体大小与版本协商规则。
- [PLUGIN_ABI.md](./PLUGIN_ABI.md)：核心插件导出 `GakuPlugin_Query`、三阶段生命周期、服务注册表、所有者绑定与多 Loader 最小兼容契约。
- [CAMERA_AUTHORITY.md](./CAMERA_AUTHORITY.md)：双层相机服务架构（`gakuloader.camera` + `gakuloader.camera-authority`）、四态状态模型、四条释放路径、Lease/Epoch 状态机与错误码约定。
- [SWING_PHYSICS.md](./SWING_PHYSICS.md)：双层摆动物理 Hook 协调服务（`gakuloader.swing-physics`），统一 `ProcessAnimation` 的 Pose Injector 与 Physics Solver 调度。
- [SWING_POLICY.md](./SWING_POLICY.md)：摆动物理策略控制与运行统计服务（`gakuloader.swing-policy`），提供租约仲裁、Seek 预热与不透明槽位绑定契约。

## 头文件与契约清单（0.1.0）

| 头文件 | 稳定性层级 | 公开服务 / 导出 | ABI 版本 | 规范说明 |
|---|---|---|---|---|
| `GakuApiVersion.h` | Metadata | 编译期版本宏（`0.1.0`） | N/A | 不参与运行时服务版本协商 |
| `GakuPlugin.h` | Stable | `GakuPlugin_Query` 与 12 项核心宿主服务 | `1` | 核心插件生命周期与基础服务 |
| `GakuPluginMetadata.h` | Stable | `GakuPlugin_QueryMetadata`、`gakuloader.plugins` | `1` | 依赖声明与只读插件目录 |
| `GakuPaths.h` | Stable | `gakuloader.paths` | `1` | UTF-16 合作目录根路径 |
| `GakuLanguage.h` | Stable | `gakuloader.language` | `1` | UI 语言偏好快照 |
| `GakuLifecycle.h` | Stable | `gakuloader.lifecycle` | `1` | 所有者级停机取消信号 |
| `GakuFileDrop.h` | Stable | `gakuloader.file-drop`、`gakuloader.file-drag` | `1` | ImGui 面板文件拖放与拖拽预览 |
| `GakuProcessLifetimeHooks.h` | Stable | `gakuloader.process-lifetime-hooks` | `1` | 将自有 Hook 不可逆提升为进程生存期 |
| `GakuCamera.h` | Developer Preview | `gakuloader.camera` | `1` | 低层相机读取与 Lease 门控写入 |
| `GakuCameraAuthority.h` | Developer Preview | `gakuloader.camera-authority` | `1` | 相机 Lease、Handoff 与状态仲裁 |
| `GakuSharedHooks.h` | Experimental | `gakuloader.shared-hooks` | `1` | DXGI SwapChain 协作链、诊断日志观察、输入抑制探测 |
| `GakuRenderCoordination.h` | Experimental | `gakuloader.render-coordination` | `1` | 相机角色、SRP/Cinemachine 共享观察与 Effective Base View 查询 |
| `GakuShadowPass.h` | Experimental | `gakuloader.shadow-pass` | `2` | `DrawActorShadowPass::AddRenderPasses` 共享观察与绕过 |
| `GakuSwingPhysics.h` | Experimental | `gakuloader.swing-physics` | `1` | 摆动物理 `ProcessAnimation` 双层 Pose Injector / Solver 调度 |
| `GakuSwingPolicy.h` | Experimental | `gakuloader.swing-policy` | `1` | 摆动物理策略租约仲裁、Seek 预热与统计观测 |
| `GakuWebPanel.h` | Experimental | `<pluginId>.web-panel/v1` | `1` | WebView2 插件面板资源与消息桥接 |
| `GakuPaths.hpp` | Optional C++ Helper | Header-only 路径包装 | `1` | 仅作用于调用方内部，不跨 ABI 边界 |
