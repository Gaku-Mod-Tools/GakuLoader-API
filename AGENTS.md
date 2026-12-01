# GakuLoader-API 代理开发指南

位于 `git-work/GakuLoader-API` 的权威单分支（`main`）、采用 MIT 许可证的 C11 / C++ 插件 ABI 与宿主服务契约仓库。

## 仓库与分支模型

- **单分支模型**：`main` 为权威分支；基于经验证的 `main` 提交创建 SemVer Tag（`vX.Y.Z`）。
- 严禁重写 `main` 上的共享历史，也不要提交 `build/`、`dist/` 或 `out/` 下的任何构建产物。

## 单一事实来源与下游同步

- `include/` 与 [manifest.json](manifest.json) 共同构成所有公共 C11/C++ 头文件的权威单一事实来源（Single Source of Truth）。
- `include/` 中的每个头文件都必须使用 LF 换行符和无 BOM 的 UTF-8 编码。
- **每次修改 `include/` 后**，必须运行 `.\tools\verify-manifest.ps1 -UpdateManifest`（或 `..\sync-gakuloader-api.ps1 -UpdateManifest`）以更新 `manifest.json` 中的字节大小与 SHA256 校验和（新增头文件时需先在 `manifest.json` 中添加对应条目）。
- 使用以下命令检查并同步下游随附副本（`GakuLoader`、`GakuMotion`、`GakuActors`、`GakuAudio`、`GakuAutoTools`、`ScreenshotManager`、`VideoExporter`）：
  - `..\sync-gakuloader-api.ps1 -Check`
  - `..\sync-gakuloader-api.ps1 -Apply`

## 严格 ABI 兼容性保持规则

遵循 [spec/STABILITY_AND_VERSIONING.md](spec/STABILITY_AND_VERSIONING.md)：

- **严禁破坏二进制兼容性**：在未进行主版本号（major）升级（或在 `1.0.0` 之前未明确进行 Preview/Experimental 次版本号升级并同步递增受影响服务的 `abiVersion`）的情况下，不得修改已冻结的 `v1` 头文件或已发布服务中的既有字段偏移、结构体大小、枚举值或函数签名。
- **增量演进**：通过新增可选服务或独立的带版本结构体（如带新版本常量的 `V2`）来扩展能力，同时确保既有的 `v1` 查询继续可用。
- **C11 内存布局规范**：跨 ABI 结构体必须使用定长整型（`uint32_t`、`int32_t`、`uint64_t`），以 `abiVersion` + `structSize` 开头，并包含显式的尾部 `reserved` 填充字段。严禁跨 ABI 边界传递 `bool`、位域（bitfields）、STL 容器、C++ 异常或 `malloc`/`free` 所有权。
- **运行时协商**：切勿依据编译期 `GakuApiVersion.h` 宏来判定运行时兼容性；必须始终通过 `abiVersion` 与 `structSize` 进行运行时协商。

## 验证入口

- **清单完整性校验**：`.\tools\verify-manifest.ps1` — 校验 `include/` 的 LF / 无 BOM 编码、文件清单、文件大小以及与 `manifest.json` 一致的 SHA256 校验和。
- **完整 ABI 与 CMake 测试套件**：`.\tests\run_tests.ps1` — 依次运行 `verify-manifest.ps1`、MSVC C11 布局 `_Static_assert` 检查（`tests/c_abi_layout_test.c`，`/TC /std:c11 /W4 /WX`）、C++20 兼容性检查（`tests/cpp_compat_test.cpp`，`/std:c++20 /W4 /WX`）、C11 示例编译（`examples/`）以及 CMake `GakuLoader::API` + CTest 构建/安装检查。
- **发布打包检查**：`.\tools\package-release.ps1` — 将自包含的发布归档打包至 `dist/`。

## 规范与文档持久化

- 将长期有效的契约规范、稳定性规则与 API 文档保留在 `spec/`（由 [spec/README.md](spec/README.md) 索引）、`docs/`（如使用）、[README.md](README.md)、[README.en.md](README.en.md) 与 [CHANGELOG.md](CHANGELOG.md) 中。
- 不要将 `docs/history/` 或阶段性会话交接、审计或临时草稿报告提交至 Git 跟踪范围（仅限本地的笔记请存放在受 `.gitignore` 忽略的 `DevAgents/handoffs/` 中）。

## 安全与作用域

- **Git 检查点与推送边界**：`feat/<name>` 与 `fix/<name>` 分支在完成一轮修改后自动本地提交以保持工作区干净；`main` 分支上的改动需经用户授权或验证通过后再本地提交。除非当前任务明确授权，否则严禁推送至远程仓库、创建 Tag 或发布 Release。
- **外部/上游 PR 过滤**：若向外部/上游仓库提交 PR，默认不要把 `AGENTS.md`、`DevAgents/` 等本地代理工作规约一并带入 PR。
- 必须如实汇报实际执行的命令及实际观测到的验证输出。
