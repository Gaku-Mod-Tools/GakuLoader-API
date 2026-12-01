# 稳定性分层与版本策略

> 当前版本：**0.1.0 (Developer Preview)**

## 1. 稳定性分层

`GakuLoader-API` 0.1.0 将全部公开头文件划分为四个层级（亦记录于 [manifest.json](../manifest.json)）：

1. **Stable (`v1`)**
   - 包括 `GakuPlugin.h`、`GakuPluginMetadata.h`、`GakuPaths.h`、`GakuLanguage.h`、`GakuLifecycle.h`、`GakuFileDrop.h`、`GakuProcessLifetimeHooks.h`。
   - 保持向后二进制兼容；在 `1.x` 之前也不会破坏既有 `V1` 结构体字段顺序、大小或语义。
2. **Developer Preview (`0.1.0`)**
   - 包括 `GakuCamera.h`（`GAKU_CAMERA_VERSION = 1u`）和 `GakuCameraAuthority.h`（`GAKU_CAMERA_AUTHORITY_VERSION = 1u`）。
   - 核心双服务架构与 Lease/Handoff 模型已在三仓实机验证，但仍处于生态扩展观察期。
   - **0.x 规则**：在 `1.0.0` 发布之前，若必须对 Preview 契约引入破坏性 ABI 变更，将同步提升受影响服务的 `abiVersion`（例如 `v1 -> v2`）并升级 API 次版本号（例如 `0.2.0`）。
3. **Experimental (`0.1.0`)**
   - 包括 `GakuSharedHooks.h`（`GAKU_SHARED_HOOKS_VERSION = 1u`）、`GakuRenderCoordination.h`（`GAKU_RENDER_COORDINATION_VERSION = 1u`）与 `GakuWebPanel.h`（`GAKU_WEB_PANEL_VERSION = 1u`）。
   - 服务当前已在宿主内启用并冻结当前字节布局，但边界仍在随着 Render/Capture 与面板能力演进，可能在 `1.0.0` 前进行修订。
4. **Optional C++ Helper**
   - 包括 `GakuPaths.hpp`。纯调用方头文件封装，不允许 C++ STL 类型跨越 DLL ABI 边界。

## 2. 编译期版本宏与运行时协商分离

- `GakuApiVersion.h` 仅用于标识 **SDK 头文件发布包版本**（`0.1.0`、`GAKU_LOADER_API_PREVIEW = 1`）。
- 运行时跨 DLL 二进制兼容性 **永远不依赖头文件包版本号**，而是通过以下两条规则独立协商：
  1. **入口导出版本**：`GakuPlugin_Query(requestedAbi, outputSize, output)` 与 `GakuPlugin_QueryMetadata(requestedAbi, outputSize, output)`。
  2. **服务版本与结构体大小**：`queryService(hostContext, name, requestedVersion, outputSize, output)` 与每个服务表 / 值结构体开头的 `abiVersion` + `structSize`。

## 3. ABI 结构与错误处理铁律

所有参与跨边界通信的 C 结构体必须遵循以下规则：

- **固定宽度与 C11 布局**：所有整数使用固定宽度类型（`uint32_t`、`int32_t`、`uint64_t`），不使用 `bool`、位域、STL 容器、C++ 异常或编译器依赖对齐技巧。
- **表头前置**：服务表与请求/输出结构体以 `abiVersion`（或 `GakuUiAppearanceV1.apiVersion`）与 `structSize` 开头，显式保留并填充尾部分配对齐字段（`reserved` / `reserved2`）。
- **调用失败不污染输出**：当查询服务或读取快照失败（返回非 `GAKU_OK`）时，宿主或提供方必须保持调用方输出缓冲区 `output` 原样不被部分写入。
- **输出缓冲区尺寸规则**：对输出结构体（如 `GakuCameraStateV1`、`GakuCameraAuthoritySnapshotV1`、`GakuPluginDescriptor`），`outputSize` 必须 `>= sizeof(目标结构体)`；对变长缓冲区读取（如 `GakuPathsV1::getRoot`、`GakuFileDropService::poll`），通过 `required` / `requiredBytes` 返回含 NUL 字节数或字符数，容量不足返回 `GAKU_E_SIZE`。
- **调用方禁止跨进程分配释放**：所有字符串与数组指针要么静态/模块生存期有效，要么在调用边界内即时拷贝，不跨 DLL 传递 `malloc`/`free` 所有权。

## 4. 演进策略（V1 到 V2）

- 绝不通过向已冻结的 `V1` 结构体末尾追加成员来“静默扩展”。
- 需要扩展能力时，应采用下列方式之一：
  1. 新增独立可选服务表（参考 `GakuPlugin.h` 中 `GakuActorEntryService` / `GakuRenderFrameService` 或 `GakuFileDrop.h` 中 `GakuFileDragService` 的做法）。
  2. 为新契约定义独立 `V2` 结构体与新版本号常量（如 `GAKU_CAMERA_VERSION_2 = 2u`），并保留原服务同时响应 `requestedVersion == 1u`。
