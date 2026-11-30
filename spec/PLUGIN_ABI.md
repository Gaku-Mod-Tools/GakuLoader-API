# 核心插件 ABI 规范（GakuPlugin ABI v1）

本文档整理 `GakuPlugin.h` 与相关 Stable 扩展头文件定义的 Loader ↔ Plugin 契约。

## 1. DLL 导出与身份

1. 每个原生插件 DLL 必须导出：
   ```c
   GAKU_PLUGIN_EXPORT GakuStatus GakuPlugin_Query(
       uint32_t requestedAbi, uint32_t outputSize, GakuPluginDescriptor* output);
   ```
   - 宿主在 Windows Loader Lock 之外调用 `GakuPlugin_Query` 一次。
   - 仅当 `requestedAbi == GAKU_ABI_VERSION (1u)`、`output != NULL` 且 `outputSize >= sizeof(GakuPluginDescriptor)` 时写入描述符，失败时保持 `output` 不变。
2. 可选导出：
   ```c
   GAKU_PLUGIN_EXPORT GakuStatus GakuPlugin_QueryMetadata(
       uint32_t requestedAbi, uint32_t outputSize, GakuPluginMetadataV1* output);
   ```
   - 在 `GakuPlugin_Query` 之后、Loader Lock 之外调用，用于声明依赖关系（`REQUIRED` / `OPTIONAL` / `CONFLICT`）、版本与辅助 DLL 列表。
   - 在 `Query` / `QueryMetadata` 中均禁止初始化 IL2CPP、UI、Hook 或后台工作线程。

## 2. 生命周期阶段

| 阶段 | 执行线程 | 允许事项 | 禁止事项 |
|---|---|---|---|
| `GakuPlugin_Query` / `_QueryMetadata` | 宿主初始化线程（Loader Lock 外） | 拷贝静态描述符与元数据 | 任何运行时初始化、Hook、线程或 Unity 调用 |
| `activate(host, &pluginState)` | 宿主激活线程（Loader Lock 外） | 保存 `GakuHostApi`、查询服务、读写配置、安装进程早期 Hook | 直接访问未就绪 Unity 托管对象、创建桌面 UI |
| `onRuntimeReady(pluginState)` | 宿主 Worker 线程（**非 Unity 主线程**） | 解析 `GameAssembly`/IL2CPP 导出与元数据、安装 IL2CPP detour | 直接操纵仅限主线程的 Unity 场景对象；阻塞过久 |
| `onTick(pluginState, deltaTime)` | Unity 主线程（每帧最多一次） | 帧级主线程逻辑、主线程队列任务已在其前排空 | 在无 Actor 时假设 Actor 存在 |
| `onActorTick(pluginState, activeActor, deltaTime)` | Unity 主线程（每个活跃 Actor 后） | Actor 级同步逻辑 | 误当成全局唯一帧泵 |
| `onDesktopUi(pluginState)` | 专用桌面 UI 线程（F1 宿主窗口内） | 使用 `gakuloader.desktop-ui` 绑定渲染面板控件 | 调用 `Create/DestroyContext`、`NewFrame`、`Render`、`Present` |
| `shutdown(pluginState)` | Unity 主线程（按激活逆序） | 停止发射新写入、释放合作 Lease、清理自持资源 | 假设在途进程级 Trampoline 会立即销毁 |

## 3. 服务注册表与所有者绑定

- **查询服务**：`host->queryService(host->hostContext, name, requestedVersion, outputSize, output)`。
- **注册服务**：`host->registerService(host->hostContext, name, tableSize, table)`。
  - `"gakuloader."` 前缀由 Loader 保留；第三方插件自定义服务应以自身 `<pluginId>.` 为前缀（如 `<pluginId>.web-panel/v1`）。
  - 注册表内的服务表必须以 `GakuServiceHeader { abiVersion, structSize }` 开头；服务函数指针在进程退出前有效。
- **Owner Token (`context`)**：由宿主在 `queryService` 时绑定到调用方插件实例。调用方不可伪造他人 `context`，宿主据此在插件禁用/退出（owner retired）后拒绝已退役所有者的写操作或返回 `GAKU_E_SHUTTING_DOWN`。
- **热卸载规则**：模块、Hook Trampoline 与宿主拥有的字符串存活至进程退出，ABI 明确不支持运行期热卸载 (`FreeLibrary` 后悬空 detour)。

## 4. 替代 Loader 实现最小兼容契约

若除 GakuLoader 外的另一 Loader 实现本规范：

1. 必须正确导出并实现 `GakuPlugin_Query` 校验流程、`GakuHostApi`（`queryService` / `registerService`）以及三阶段线程约束（尤其是 `onRuntimeReady` 不假设为主线程、`onTick` / `onActorTick` 严格位于 Unity 主线程）。
2. 核心必选宿主服务：`gakuloader.log`、`gakuloader.runtime`、`gakuloader.main-thread`、`gakuloader.hooks`；未实现的扩展服务必须在 `queryService` 时明确返回 `GAKU_E_UNAVAILABLE`（并保持输出缓冲区不动），禁止返回残缺函数指针。
3. 不可破坏 `gakuloader.actor-entry`（单 detour + `BEFORE`/`AFTER` 顺序执行）与 `gakuloader.render-frame`（外层渲染循环观察）的单宿主占有契约。
