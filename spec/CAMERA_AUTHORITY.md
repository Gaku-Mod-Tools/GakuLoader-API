# Camera & Camera Authority 规范（0.1.0 Developer Preview）

> 相关头文件：[GakuCamera.h](../include/GakuCamera.h)、[GakuCameraAuthority.h](../include/GakuCameraAuthority.h)

## 1. 设计目标与双服务拆分

为避免大型插件（如 `GakuMotion`、`GakuActors`、`GakuVRify`）与只需要简单读/改相机的小型插件互相踩踏，相机能力拆分为两张独立服务表：

1. **低层相机服务 `gakuloader.camera`**（`GakuCameraServiceV1`）
   - 负责只读检查与直接状态读写：`isReady`、`getMainCamera`、`isCameraAlive`、`getTransform`、`readState`、`writeState`。
   - **读取开放**：任何插件在 Unity 主线程均可调用 `readState`（失败不污染 `outState`）。
   - **Lease 门控写入**：`writeState(..., resourceMask, leaseId)` 受 Authority 门控：
     - `leaseId == 0`：仅当目标相机当前没有被活跃 Authority Lease 占有所请求的 `resourceMask` 时允许写入（便于轻量插件无需接入 Authority）；若被活跃 Lease 保护则返回 `GAKU_E_CONFLICT`。
     - `leaseId != 0`：必须精确匹配当前活跃 Lease ID，且不得超过该 Lease 被授予的 `resourceMask`（否则返回 `GAKU_E_CAMERA_STALE_LEASE` 或 `GAKU_E_CONFLICT`）。

2. **高阶仲裁服务 `gakuloader.camera-authority`**（`GakuCameraAuthorityServiceV1`）
   - 提供合作 Provider 注册、单槽活跃 Lease / Epoch、异步/同步 Handoff 交接、DesiredState 合并与诊断快照。
   - **架构立场**：v1 采用**单槽全局活跃 Lease**（在同一主相机上同一时刻最多一个活跃拥有者），不引入复杂多相机并发权重调度器。

## 2. 四态状态模型

为区分相机原始状态与插件覆盖状态，运行时维护四个概念状态：

1. **Native Baseline**：游戏原生帧写入前记录/保持的原生位置、旋转、FOV、正交与裁剪面基线。
2. **DesiredState（`GakuCameraDesiredStateV1`）**：当前 `ACTIVE` Lease 持有者通过 `submitState` 提交的期望状态（含 `resourceMask` 与 `suppressMask`）。
3. **Handoff Seed**：在 `REQUEST_HANDOFF` 交接发生时，从现役控制方接手瞬间捕获的实时 Pose/FOV 初始种子，用于新接手方无缝衔接而不发生视角跳变。
4. **Effective State**：经 Authority Hook / `BeginCameraRendering` 前裁决后实际写入 Unity `Camera` / `Transform` 的最终状态。

## 3. 四条释放路径语义

Authority 与接入方必须严格区分以下四条路径，不可混用：

| 路径 | 触发源 / 标志 | 对实时 Pose/FOV 的处理 | 对辅助状态（VLDOF / Cinemachine）的处理 |
|---|---|---|---|
| **Capture（截图临时释放）** | 摄影棚/内置快门捕获 | 仅针对游戏捕获链路按插件自身捕获边界处理，**不破坏**权威 Lease 的连续性模型 | 仅按单帧捕获需要临时退让 |
| **Handoff（交接释放）** | `acquireLease(..., GAKU_CAMERA_ACQUIRE_REQUEST_HANDOFF)` + `confirmRelease` 或 `releaseLease(..., GAKU_CAMERA_RELEASE_HANDOFF)` | **保留实时 Pose / FOV** 作为连续视觉桥接 | 恢复 VLDOF / Cinemachine 等辅助覆盖或由接手方通过 `suppressMask` 接管 |
| **Restore Native（恢复原生）** | `releaseLease(leaseId, GAKU_CAMERA_RELEASE_RESTORE_NATIVE)` | 恢复到游戏 **Native Baseline** | 撤销 VLDOF 抑制与 Cinemachine 阻尼/矫正抑制，归还游戏控制权 |
| **Shutdown / Retire（停机或卸载退出）** | 宿主关闭、插件退役或 `unregisterProvider` | 自动撤销该拥有者的 Active / Pending Lease 并安全归还原生 | 清理挂起的释放回调与辅助抑制，保证不留孤立锁定状态 |

## 4. Lease / Epoch 状态机与交接时序

```text
  NONE ──acquireLease(空闲)─────────────────────────► ACTIVE (epoch++)
   ▲                                                     │
   │                                    acquireLease(REQUEST_HANDOFF)
   │                                                     ▼
   │◄──confirmRelease / releaseLease / FORCE_PREEMPT── PENDING
```

- **获取模式（`GakuCameraAcquireFlags`）**：
  - `GAKU_CAMERA_ACQUIRE_DEFAULT (0)`：仅空闲时成功；若已有活跃持有者，返回 `GAKU_E_CONFLICT`。
  - `GAKU_CAMERA_ACQUIRE_REQUEST_HANDOFF`：向现役已注册 Provider 发送 `onReleaseRequested(userData, leaseId, GAKU_CAMERA_RELEASE_HANDOFF)`。
    - 若当前无合作 Provider 可响应，返回 `GAKU_E_CAMERA_NO_PROVIDER`。
    - 若已有另一笔 Pending 交接在进行，返回 `GAKU_E_CAMERA_PENDING_BUSY`。
    - 现役 Provider 必须立即停止写入旧状态，并在回调内同步或于后续主线程 Tick 异步调用 `confirmRelease(leaseId, GAKU_OK)`。`confirmRelease` 成功前新请求方 Lease 处于 `PENDING`，一旦失败或取消，Coordinator 清理悬挂的 Pending 槽位防止死锁。
  - `GAKU_CAMERA_ACQUIRE_FORCE_PREEMPT`：强制抢占当前拥有者，撤销其 Lease，递增 `epoch` 并直接激活新 Lease（用于异常恢复与用户显式切换）。
- **Epoch 身份语义**：每次成功激活新 Lease 或权威重新归于可用时 `epoch` 单调递增；`leaseId` 在进程内唯一标识单次租约，非零失效 `leaseId` 永不复用。
- **`unregisterProvider` 与已退役拥有者**：注销 Provider 必须同时清理该 Provider 拥有的 Active 与 Pending Lease，避免后续回调悬空或状态机卡死。

## 5. 线程、坐标约定与错误码

### 5.1 线程纪律
- `gakuloader.camera` 与 `gakuloader.camera-authority` 的操作必须在 **Unity 主线程** 上调用（`GakuCameraAuthorityServiceV1::getSnapshot` 等明确标注为诊断查询的接口除外，非主线程调用会返回 `GAKU_E_CAMERA_WRONG_THREAD`）。
- 所有回调（`onReleaseRequested`、`onAuthorityAvailable`、`onBeforeCameraRender`）均保证在 **Unity 主线程** 触发。其中 `onBeforeCameraRender` 仅在每次有效渲染帧（并防重入/双触发）且该 Provider 当前持有 `ACTIVE` Lease 时触发。

### 5.2 坐标、FOV 与裁剪面单位约定
- `position[3]`：Unity 世界空间左手系米制坐标 `(x, y, z)`（`+Y` 向上，`+Z` 向前）。
- `rotation[4]`：Unity 世界空间单位四元数 `(x, y, z, w)`。
- `fov`：垂直视场角（degrees，有效范围 `1.0 .. 179.0`）。
- `orthographicSize`：正交模式下世界半高（米，`> 0`），仅当设置 `GAKU_CAMERA_STATE_ORTHOGRAPHIC` 时生效。
- `nearClipPlane` / `farClipPlane`：世界裁剪距离（米，`> 0` 且 `far > near`），仅当设置 `GAKU_CAMERA_STATE_HAS_CLIP` 时参与校验；在 `GakuCameraDesiredStateV1` 或写入中传入 `<= 0` 表示保持当前裁剪面不变。

### 5.3 状态码语义
- `GAKU_OK (0)`：成功。
- `GAKU_E_INVALID_ARGUMENT (-1)`：空指针、非法枚举、`resourceMask == 0`、无效结构参数。
- `GAKU_E_VERSION (-2)` / `GAKU_E_SIZE (-3)`：`abiVersion` 或 `structSize`/`outputSize` 不匹配。
- `GAKU_E_UNAVAILABLE (-4)`：宿主或游戏相机基础设施尚未就绪。
- `GAKU_E_CONFLICT (-5)`：活跃 Lease 拒绝无 Lease / 越权写入，或 `ACQUIRE_DEFAULT` 遇到现有拥有者。
- `GAKU_E_CAMERA_WRONG_THREAD (-1001)`：未在 Unity 主线程调用。
- `GAKU_E_CAMERA_STALE_LEASE (-1002)`：过期、已吊销或已切换的 `leaseId`。
- `GAKU_E_CAMERA_PENDING_BUSY (-1003)`：已有另一笔 Pending Handoff 事务尚未完结。
- `GAKU_E_CAMERA_NO_PROVIDER (-1004)`：`REQUEST_HANDOFF` 无法找到可合作移交的 Provider。

### 5.4 能力位 (`GakuCameraCapabilityFlags`)
通过 `GakuCameraAuthoritySnapshotV1.capabilityMask` 公开当前宿主运行态实际已激活的子系统能力：
- `GAKU_CAMERA_CAP_AUTHORITY (1 << 0)`：Lease 与 Handoff 协调器就绪。
- `GAKU_CAMERA_CAP_FOCUS_SUPPRESS (1 << 1)`：VLDOF 景深焦距抑制可用。
- `GAKU_CAMERA_CAP_CINEMACHINE (1 << 2)`：Cinemachine PushState 抑制可用。
- `GAKU_CAMERA_CAP_HOOKS_INSTALLED (1 << 3)`：统一底层相机运行时 Hook 已安装。

## 6. v1 明确非目标（后续版本边界）

以下能力刻意 **不** 纳入 `0.1.0` / `v1` Camera Authority：
- 多相机并行独立 Lease（如主相机与离屏镜像/自定义 RenderTexture 相机分别建槽）。
- XR 双眼立体重投影与头显姿态注入（`GakuVRify` 复合管线）。
- 统一的 Render Pass / Video Exporter 帧捕获调度 ABI（Rendering & Capture Coordination，待 Camera 契约稳定后另起独立接口）。
- 绕过 Loader / IL2CPP 直接以原生汇编或私人 Detour 修改 `Camera`/`Transform` 的非托管插件无法在编译期禁止，但会在运行时经由 `externalConflictCount`（拦截的外部写入计数）体现在快照诊断中。
