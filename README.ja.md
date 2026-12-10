# GakuLoader-API `v0.1.0` (Developer Preview)

> **開発者プレビュー版に関するお知らせ（Developer Preview）**：現在のバージョンは **`0.1.0`** です。コアプラグイン ABI（`v1`）の契約は安定しています。`gakuloader.camera` および `gakuloader.camera-authority` は `GakuLoader`、`GakuMotion`、`GakuActors` 間でプロトタイプ検証が完了し、Developer Preview として公開されています。`1.0.0` より前に Preview または Experimental ヘッダーへ破壊的な ABI 変更が必要になった場合は、影響を受けるサービスの `abiVersion` とパッケージのマイナーバージョン（`0.2.0`）を同時に引き上げます。

[简体中文](./README.md) | [English](./README.en.md) | **日本語** · [仕様インデックス](./spec/README.md) | [変更履歴](./CHANGELOG.md)

`GakuLoader-API` は、`GakuLoader` プラグインエコシステムから独立して抽出された **MIT ライセンスの C11 / C++ ヘッダー契約リポジトリ**であり、プラグインと互換ローダー実装の Single Source of Truth（信頼できる唯一の情報源）として機能します。

## 契約の安定性ティア

| ティア | 含まれるヘッダー | 説明 |
|---|---|---|
| **Metadata** | [GakuApiVersion.h](./include/GakuApiVersion.h) | コンパイル時の SDK パッケージバージョンマクロ（`0.1.0`、`GAKU_LOADER_API_PREVIEW = 1`）。実行時の交渉には引き続き各サービスの `abiVersion` と `structSize` を使用します |
| **Stable (`v1`)** | [GakuPlugin.h](./include/GakuPlugin.h), [GakuPluginMetadata.h](./include/GakuPluginMetadata.h), [GakuPaths.h](./include/GakuPaths.h), [GakuLanguage.h](./include/GakuLanguage.h), [GakuLifecycle.h](./include/GakuLifecycle.h), [GakuFileDrop.h](./include/GakuFileDrop.h), [GakuProcessLifetimeHooks.h](./include/GakuProcessLifetimeHooks.h) | コアプラグイン ABI と安定済みのホスト拡張（後方バイナリ互換性を維持） |
| **Developer Preview (`0.1.0`)** | [GakuCamera.h](./include/GakuCamera.h), [GakuCameraAuthority.h](./include/GakuCameraAuthority.h) | 低レベルカメラ読み書き (`gakuloader.camera`) と Lease / Handoff 調停 (`gakuloader.camera-authority`) |
| **Experimental (`0.1.0`)** | [GakuSharedHooks.h](./include/GakuSharedHooks.h), [GakuRenderCoordination.h](./include/GakuRenderCoordination.h), [GakuWebPanel.h](./include/GakuWebPanel.h) | DXGI SwapChain 協調チェーン / ログ・入力プローブ、カメラロールと SRP/Cinemachine 描画協調、および WebView2 プラグインパネルサービス |
| **Optional C++ Helper** | [GakuPaths.hpp](./include/GakuPaths.hpp) | 呼び出し側専用のヘッダーオンリー C++ ラッパー（C ABI 境界を越えて STL を渡しません） |

14 個すべてのヘッダーの正確な SHA256 チェックサムとサービスメタデータは [manifest.json](./manifest.json) に記載されています。

## 導入方法

### 1. Vendored コピー（スタンドアロン・オフラインビルド推奨）
必要なヘッダーを `include/` からプラグインプロジェクトの `include/` ディレクトリへコピーし、以下のスクリプトで [manifest.json](./manifest.json) との整合性（ファイル一覧、LF 改行コード、SHA256 チェックサム）を検証できます：

```powershell
# include/ と manifest.json の整合性を検証
powershell -ExecutionPolicy Bypass -File tools/verify-manifest.ps1
```

### 2. CMake (`GakuLoader::API`)
```cmake
add_subdirectory(path/to/GakuLoader-API)
target_link_libraries(my_plugin PRIVATE GakuLoader::API)
```

または `cmake --install` でインストールした上で `find_package(GakuLoaderAPI 0.1 CONFIG REQUIRED)` 経由で取り込むこともできます。

### 3. MSBuild (`.props`)
`.vcxproj` で [msbuild/GakuLoaderAPI.props](./msbuild/GakuLoaderAPI.props) をインポートすると、`include/` がインクルードディレクトリへ自動追加されます。

### 4. GitHub Release ZIP
`tools/package-release.ps1` を実行すると、自己完結型の配布アーカイブ `dist/GakuLoader-API-0.1.0-preview.zip` と `.sha256` が生成されます。

## ローカル検証

```powershell
powershell -ExecutionPolicy Bypass -File tests/run_tests.ps1
```

このスクリプトは以下を自動検証します：
- 厳格な C11 (`/TC /std:c11 /W4 /WX`) における構造体サイズとフィールドオフセットの `_Static_assert`
- 厳格な C++20 (`/std:c++20 /W4 /WX`) におけるヘッダーインクルードおよび `GakuPaths.hpp` のコンパイル互換性
- [examples/minimal_plugin.c](./examples/minimal_plugin.c) と [examples/camera_provider_example.c](./examples/camera_provider_example.c) の警告ゼロでのコンパイル
- `manifest.json` の整合性検証および CMake + CTest ビルドテスト

## ライセンス

本リポジトリ内のすべてのヘッダー、仕様書、サンプル、およびツールコードは [MIT License](./LICENSE) のもとで公開されています。ホスト `GakuLoader` 本体の実装コードは、それぞれのリポジトリにて固有のライセンスに基づき個別に管理されています。
