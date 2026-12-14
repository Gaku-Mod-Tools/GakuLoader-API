# Swing Physics 协作调度规范（Experimental v1）

> 相关头文件：[GakuSwingPhysics.h](../include/GakuSwingPhysics.h)
> 服务名称：`gakuloader.swing-physics`（`GAKU_SWING_PHYSICS_VERSION = 1u`）

## 1. 设计目标与问题背景

`ActorAnimation.ActorAnimationSwingJobSkeleton::ProcessAnimation`（签名 `void (*)(void* swingOrSkeleton, void* stream)`）可能同时存在多份 **Burst 编译特化入口**（`lib_burst_generated.dll` 中单次会话最多可出现 4 个以上目标地址）以及 **Managed IL2CPP 入口**（`method->function`）。

多个插件对同一 `ProcessAnimation` 入口各自安装互斥 MinHook 会导致跳板互相覆盖、返回地址（`_ReturnAddress()`）失真或作用域清理遗漏。`gakuloader.swing-physics` 由宿主对每个唯一目标地址最多持有**一个**进程生存期（process-lifetime）MinHook Detour，并在 Detour 入口统一捕获 `callerReturnAddress`，随后按双层模型分发：

1. **Layer 1：Pose Injector（`Before` / `After` 观察与注入层）**
   - 典型使用方：`GakuBurstBridge` / `GakuMotion`。
   - `onBeforeProcessAnimation(userData, target, swingOrSkeleton, stream, callerReturnAddress, flags)`：在物理求解前执行，用于校验 `callerReturnAddress`、向 `stream` 写入自定义骨骼姿态，以及开启线程局部（thread-local）力过滤作用域。
   - `onAfterProcessAnimation(userData, target, swingOrSkeleton, stream, flags)`：**保证按逆序（LIFO）执行**——只要某个 Injector 的 `onBeforeProcessAnimation` 在本次调用中执行过，即使 Layer 2 Solver 跳过（bypass）了原生游戏求解器，其 `onAfterProcessAnimation` 也必定在同一线程上被调用，用于安全撤销线程局部状态。

2. **Layer 2：Physics Solver（`Wrapper` / `Replacer` 物理求解层）**
   - 典型使用方：`GakuLocalify` 中的 `SwingPhysicsFix`。
   - `onProcessAnimation(userData, target, swingOrSkeleton, stream, callerReturnAddress, invokeOriginal, originalContext)`：在所有匹配的 Layer 1 `onBeforeProcessAnimation` 执行完毕后接收已经注入姿态的 `stream`。
   - Solver 可执行自定义固定步长（fixed-timestep）求解，并按需调用 `invokeOriginal(originalContext)` 0 次、1 次或多次；在插值帧等场景也可完全跳过 `invokeOriginal`。
   - 若当前目标没有匹配的 Solver，宿主直接调用原生游戏实现。

## 2. 初始化顺序无关性与多目标共享语义

为同时兼容 **启动期发现多目标**（如 `SwingPhysicsFix` 扫描最多 4 个 Burst 目标 + 1 个 Managed 目标）与 **运行期懒发现单目标**（如 `GakuBurstBridge` 运行时动态定位 Burst 入口）：

- **幂等 `acquireTarget`**：
  - 多个插件对同一个 `target` 地址调用 `acquireTarget` 时，宿主幂等成功（`GAKU_OK`），共享同一条过程生存期 MinHook Detour，绝不重复挂钩。
  - 若先调用方传入 `GAKU_SWING_TARGET_UNKNOWN`，后调用方传入 `BURST` 或 `MANAGED`，宿主将目标类型升级为已知类型；若两个已知非 `UNKNOWN` 类型互相冲突，返回 `GAKU_E_CONFLICT`。
  - 遵循 GakuLoader 进程生存期 Hook 语义，`releaseTarget` 仅释放调用方的引用记录，底层跳板保持至进程退出，避免并发 Job 线程卸载竞态。
  - 兼容宿主每次会话至少支持 `GAKU_SWING_MIN_TARGET_CAPACITY`（`8`）个并发目标。
- **注册与目标发现解耦**：
  - `registerPoseInjector` 与 `registerSolver` 既可在 `acquireTarget` 之前调用（例如在 `onRuntimeReady` 阶段提前注册），也可在 `acquireTarget` 之后调用。
  - 通过 `target == NULL` 配合 `targetKindMask`（`0u` 即 `GAKU_SWING_TARGET_MASK_ALL`，或指定 `BURST` / `MANAGED` 位掩码）可通配匹配所有后续/已获取的目标；传入具体 `target != NULL` 则仅匹配该精确地址。
- **Solver 仲裁规则**：
  - 同一目标地址同时最多受一个 Solver 支配。两个具体 `target` 相同的 Solver 冲突，或两个通配 `targetKindMask` 存在位重叠的 Solver 冲突时，返回 `GAKU_E_CONFLICT`。
  - 若具体 `target` Solver 与通配 Solver 并存，具体 `target` Solver 优先级高于通配 Solver。

## 3. 线程安全契约

- `ProcessAnimation` 由 Unity Job System Worker 线程与主线程并发调用。
- `onBeforeProcessAnimation`、`onProcessAnimation`、`onAfterProcessAnimation` 回调**必须线程安全且可重入**；禁止在回调内执行仅限主线程的 UI/IL2CPP 阻塞操作。
- 宿主在单次调用栈帧内捕获本次激活的 Injector 列表（并按原序执行 `Before`，按逆序 LIFO 执行 `After`），确保与并发的 `unregisterPoseInjector` 调用隔离。

## 4. 状态码约定

- `GAKU_OK (0)`：操作成功。
- `GAKU_E_INVALID_ARGUMENT (-1)`：空指针、无效 `targetKind`、非零保留 `flags`、`onProcessAnimation == NULL`，或 Pose Injector 同时缺少 `Before` 与 `After` 回调。
- `GAKU_E_VERSION (-2)` / `GAKU_E_SIZE (-3)`：`abiVersion` 或 `structSize` / `outputSize` 不匹配。
- `GAKU_E_CONFLICT (-5)`：目标类型冲突，或 Layer 2 Solver 目标/掩码冲突。
- `GAKU_E_LIMIT (-7)`：超出宿主目标或注册槽位容量上限。
- `GAKU_E_UNAVAILABLE (-4)`：目标地址无法挂钩或服务尚未就绪。
