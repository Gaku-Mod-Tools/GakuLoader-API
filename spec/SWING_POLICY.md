# Swing Physics Policy 协调规范（Experimental v1）

> 相关头文件：[GakuSwingPolicy.h](../include/GakuSwingPolicy.h)
> 配套服务：`gakuloader.swing-physics`（[GakuSwingPhysics.h](../include/GakuSwingPhysics.h)）
> 服务名称：`gakuloader.swing-policy`（`GAKU_SWING_POLICY_VERSION = 1u`）

## 1. 设计目标与服务拆分

`gakuloader.swing-physics` 负责 **执行面**（单次 MinHook Detour 持有、Layer 1 Pose Injector 与 Layer 2 Physics Solver 分发），而 `gakuloader.swing-policy` 负责 **控制与观测面**：

1. **摆脱私有 DLL 硬编码**：`GakuStage`、`VideoExporter`、`GakuMotion` 不再通过 `GetModuleHandleW("GakuLocalify.dll")` 查找私有导出函数，统一通过宿主服务 `gakuloader.swing-policy` 下发求解策略并读取运行统计。
2. **多插件策略仲裁**：当舞台插件、录像导出器与本地化插件同时运行（例如 120 FPS 排演期间触发 60/120 FPS 离线导出）时，由宿主基于 Lease 仲裁出唯一生效策略，并在临时会话结束或插件卸载后自动恢复原有策略。
3. **版本解耦与不透明绑定**：以 `ActorAnimationSwingJobSkeleton.dynamicBones` `NativeList` 头指针（`listKey`）作为标准槽位主键；对依赖游戏内部结构体的 `ActorAnimationManageProperty` 修复数据，仅以可选的不透明字节切片（`bindingData` + `bindingSize` + `bindingKind`）传递，不支持该能力的 Provider 可安全忽略。

## 2. 角色模型

- **Provider（策略执行方）**：典型为实现 Layer 2 Solver 的插件（如 `gkms-localify-dmm` 的 `SwingPhysicsFix` 或独立物理插件）。
  - 同一时刻最多允许一个活跃 Provider 注册（`registerProvider`；重复注册返回 `GAKU_E_CONFLICT`）。
  - 在宿主仲裁产生变化时，宿主在 **Unity 主线程** 调用 `onPolicyUpdated(userData, effective)` 推送有效策略；Provider 应在回调内拷贝到自管理的无锁/双缓冲快照中供 Job System Worker 线程读取，**严禁**在 Worker 线程阻塞等待宿主或主线程锁。
  - Provider 可通过 `readStats` 回调或主动调用 `publishStats` 提供运行时统计。
- **Consumer（策略请求方）**：典型为 `GakuStage`、`VideoExporter`、`GakuMotion`。
  - 通过 `acquireLease` 获取 `GLOBAL` 或 `SLOTS` 作用域的 Lease，通过 `submitPolicy` 提交策略与可选槽位清单，结束时调用 `releaseLease`。

## 3. 仲裁规则与 Lease 状态机

1. **Exclusive 会话租约（`GAKU_SWING_POLICY_ACQUIRE_EXCLUSIVE`）**：
   - 用于录像/离线导出等需要强一致步进的临时会话，同一时刻最多存在一个 `EXCLUSIVE` Lease。
   - 若已存在 `EXCLUSIVE` Lease，未带 `FORCE_PREEMPT` 时返回 `GAKU_E_CONFLICT`；带 `FORCE_PREEMPT` 时吊销旧独占 Lease 并激活新 Lease。
   - 在 `EXCLUSIVE` Lease 存续期间，所有非独占 Lease 进入 `GAKU_SWING_LEASE_OVERRIDDEN` 状态（宿主保留其已提交策略）；当 `EXCLUSIVE` Lease 释放后，非独占 Lease 自动恢复 `GAKU_SWING_LEASE_ACTIVE` 并触发 `onPolicyUpdated`。
2. **非独占租约（`GAKU_SWING_POLICY_ACQUIRE_DEFAULT`）**：
   - `SCOPE_GLOBAL` 仅允许至多一个非独占全局 Lease（冲突返回 `GAKU_E_CONFLICT`）。
   - `SCOPE_SLOTS` 允许多个不重叠 `listKey` 的槽位租约共存并合并给 Provider；若提交了已被其他活跃 `SCOPE_SLOTS` Lease 占用的 `listKey`，返回 `GAKU_E_CONFLICT`。
3. **`seekGeneration` 单调性**：
   - 宿主对外暴露的 `effective.seekGeneration` 严格单调递增：当生效租约推进其 `request.seekGeneration` 或有效租约集合发生切换时自动递增，确保 Provider 能够可靠触发重置与预热。

## 4. 策略模式（`GakuSwingPolicyMode`）

| 模式枚举 | 含义 | Provider 降级与兼容语义 |
|---|---|---|
| `DEFAULT (0)` | 遵循 Provider 默认/用户设置 | 不覆盖插件自身配置 |
| `AUTO_SMOOTH (1)` | 帧率无关的平滑物理 | 若启用连续求解器则走连续求解，否则走固定步进 + 姿态插值 |
| `FIXED_HZ (2)` | 原版求解器固定步进 | 按 `targetHz`（默认 60）步进，结合 `INTERPOLATE` 标志在高帧率帧插值 |
| `CONTINUOUS (3)` | 自研连续子步求解器 | 若 Provider 不含 `CAP_CONTINUOUS`，降级为 `FIXED_HZ` |
| `NATIVE (4)` | 原生透传 | 跳过自定义/固定步进干预，直接调用游戏原生实现 |

## 5. 线程与内存契约

- `registerProvider`、`unregisterProvider` 可在 `onRuntimeReady` 阶段或 Unity 主线程调用；`acquireLease`、`submitPolicy`、`releaseLease` **必须在 Unity 主线程调用**（否则返回 `GAKU_E_UNAVAILABLE`）。
- `onPolicyUpdated` 中传入的 `effective`、`effective->slots` 及 `bindingData` 指针**仅在回调期间有效**；Provider 必须在回调返回前完成拷贝。
- `queryEffectivePolicy`、`publishStats`、`getSnapshot`、`getRuntimeStats` 为线程安全查询/发布接口；`queryEffectivePolicy` 写入调用方提供的缓冲区，不暴露宿主内部指针。
- 当所属插件停机或被宿主 Retire 时，宿主自动注销其 Provider 身份并释放名下所有 Lease，同时重新计算并向现存 Provider 推送回退后的有效策略。
