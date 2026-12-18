#include "GakuApiVersion.h"
#include "GakuPlugin.h"
#include "GakuPluginMetadata.h"
#include "GakuPluginManagement.h"
#include "GakuFileDrop.h"
#include "GakuProcessLifetimeHooks.h"
#include "GakuPaths.h"
#include "GakuLanguage.h"
#include "GakuLifecycle.h"
#include "GakuCamera.h"
#include "GakuCameraAuthority.h"
#include "GakuSharedHooks.h"
#include "GakuRenderCoordination.h"
#include "GakuShadowPass.h"
#include "GakuSwingPhysics.h"
#include "GakuSwingPolicy.h"
#include "GakuWebPanel.h"
#include <stddef.h>
#include <string.h>

_Static_assert(GAKU_LOADER_API_VERSION_MAJOR == 0u, "api major version");
_Static_assert(GAKU_LOADER_API_VERSION_MINOR == 3u, "api minor version");
_Static_assert(GAKU_LOADER_API_VERSION_PATCH == 0u, "api patch version");
_Static_assert(GAKU_LOADER_API_PREVIEW == 1, "api preview flag");
_Static_assert(GAKU_LOADER_API_VERSION == GAKU_LOADER_API_MAKE_VERSION(0u, 3u, 0u), "packed api version");

_Static_assert(offsetof(GakuHostApi, abiVersion) == 0, "version must be first");
_Static_assert(offsetof(GakuHostApi, structSize) == sizeof(uint32_t), "size must be second");
_Static_assert(offsetof(GakuPluginDescriptor, structSize) == sizeof(uint32_t), "descriptor header");
_Static_assert(offsetof(GakuPluginDescriptor, activate) == 32, "activation follows identity");
_Static_assert(offsetof(GakuPluginDescriptor, onTick) == 48, "frame tick follows runtime-ready");
_Static_assert(offsetof(GakuPluginDescriptor, onActorTick) == 56, "actor tick follows frame tick");
_Static_assert(sizeof(GakuPluginDescriptor) == 80, "x64 v1 descriptor layout");
_Static_assert(sizeof(GakuServiceHeader) == 8, "table header layout");
_Static_assert(sizeof(GakuLogService) == 24, "log service layout");
_Static_assert(sizeof(GakuRuntimeService) == 40, "runtime service layout");
_Static_assert(sizeof(GakuPathsV1) == 32, "optional path service layout");
_Static_assert(offsetof(GakuPathsV1, context) == 8, "path service owner token");
_Static_assert(offsetof(GakuPathsV1, getRoot) == 16, "path service getter");
_Static_assert(offsetof(GakuPathsV1, ensureRoot) == 24, "path service creator");
_Static_assert(sizeof(GakuMainThreadService) == 32, "main-thread service layout");
_Static_assert(sizeof(GakuHookRequest) == 24, "hook request layout");
_Static_assert(sizeof(GakuHookService) == 40, "hook service layout");
_Static_assert(sizeof(GakuProcessLifetimeHooksV1) == 24, "process lifetime extension layout");
_Static_assert(sizeof(GakuHotkeyBinding) == 48, "hotkey binding layout");
_Static_assert(sizeof(GakuHotkeyService) == 32, "hotkey service layout");
_Static_assert(sizeof(GakuDesktopUiBinding) == 40, "ImGui binding layout");
_Static_assert(sizeof(GakuDesktopUiService) == 16, "ImGui service layout");
_Static_assert(sizeof(GakuFileDropTarget) == 24, "file drop target extension layout");
_Static_assert(sizeof(GakuFileDropResult) == 16, "file drop result extension layout");
_Static_assert(sizeof(GakuFileDropService) == 32, "file drop service extension layout");
_Static_assert(offsetof(GakuFileDropService, context) == 8, "file drop owner token");
_Static_assert(sizeof(GakuFileDragState) == 32, "file drag state layout");
_Static_assert(sizeof(GakuFileDragService) == 24, "file drag service layout");
_Static_assert(sizeof(GakuUiAppearanceV1) == 16, "appearance v1 layout");
_Static_assert(sizeof(GakuAppearanceService) == 16, "appearance service layout");
_Static_assert(GAKU_LANGUAGE_VERSION == 1u, "optional language service version");
_Static_assert(sizeof(GakuUiLanguageV1) == 16, "language value layout");
_Static_assert(offsetof(GakuUiLanguageV1, abiVersion) == 0, "language value version");
_Static_assert(offsetof(GakuUiLanguageV1, structSize) == 4, "language value size");
_Static_assert(offsetof(GakuUiLanguageV1, language) == 8, "language value choice");
_Static_assert(offsetof(GakuUiLanguageV1, reserved) == 12, "language value reserved");
_Static_assert(sizeof(GakuLanguageServiceV1) == 16, "optional language service layout");
_Static_assert(sizeof(GakuLifecycleServiceV1) == 24, "optional lifecycle service layout");
_Static_assert(offsetof(GakuLifecycleServiceV1, context) == 8, "lifecycle owner token");
_Static_assert(offsetof(GakuLifecycleServiceV1, isStopping) == 16, "lifecycle cancellation getter");
_Static_assert(offsetof(GakuLanguageServiceV1, getLanguage) == 8, "language service getter");
_Static_assert(GAKU_LANGUAGE_ENGLISH == 0u && GAKU_LANGUAGE_SIMPLIFIED_CHINESE == 1u &&
    GAKU_LANGUAGE_TRADITIONAL_CHINESE == 2u && GAKU_LANGUAGE_JAPANESE == 3u, "stable language ids");
_Static_assert(sizeof(GakuDesktopWindowService) == 40, "desktop window layout");
_Static_assert(sizeof(GakuFileDialogRequest) == 32, "file request layout");
_Static_assert(sizeof(GakuFileDialogResult) == 20, "file result layout");
_Static_assert(sizeof(GakuFileDialogService) == 40, "file service layout");
_Static_assert(sizeof(GakuActorEntryBinding) == 40, "actor entry binding layout");
_Static_assert(sizeof(GakuActorEntryService) == 32, "actor entry service layout");
_Static_assert(sizeof(GakuRenderFrameBinding) == 40, "render frame binding layout");
_Static_assert(sizeof(GakuRenderFrameService) == 32, "render frame service layout");
_Static_assert(sizeof(GakuRenderFrameStatusService) == 16, "render frame status service layout");
_Static_assert(GAKU_METADATA_ABI_VERSION == 1u, "metadata abi version");
_Static_assert(GAKU_PLUGINS_SERVICE_VERSION == 1u, "plugins service version");
_Static_assert(GAKU_DEPENDENCY_REQUIRED == 1u && GAKU_DEPENDENCY_OPTIONAL == 2u &&
    GAKU_DEPENDENCY_CONFLICT == 3u, "stable dependency kinds");
_Static_assert(GAKU_PLUGIN_STATE_NOT_FOUND == 0u && GAKU_PLUGIN_STATE_DISABLED == 1u &&
    GAKU_PLUGIN_STATE_DEPENDENCY_ERROR == 2u && GAKU_PLUGIN_STATE_INCOMPATIBLE == 3u &&
    GAKU_PLUGIN_STATE_QUERIED == 4u && GAKU_PLUGIN_STATE_ACTIVATED == 5u &&
    GAKU_PLUGIN_STATE_RUNTIME_READY == 6u && GAKU_PLUGIN_STATE_FAILED == 7u, "stable plugin load states");
_Static_assert(sizeof(GakuPluginLocalizedTextV1) == 16, "localized text v1 layout");
_Static_assert(offsetof(GakuPluginLocalizedTextV1, languageTag) == 0, "localized text languageTag");
_Static_assert(offsetof(GakuPluginLocalizedTextV1, text) == 8, "localized text body");
_Static_assert(sizeof(GakuPluginDependencyV1) == 32, "dependency v1 layout");
_Static_assert(offsetof(GakuPluginDependencyV1, pluginId) == 0, "dependency pluginId");
_Static_assert(offsetof(GakuPluginDependencyV1, displayName) == 8, "dependency displayName");
_Static_assert(offsetof(GakuPluginDependencyV1, versionRange) == 16, "dependency versionRange");
_Static_assert(offsetof(GakuPluginDependencyV1, kind) == 24, "dependency kind");
_Static_assert(offsetof(GakuPluginDependencyV1, reserved) == 28, "dependency reserved");
_Static_assert(GAKU_METADATA_V1_BASE_SIZE == 144, "metadata v1 base size");
_Static_assert(sizeof(GakuPluginMetadataV1) == 152, "plugin metadata v1 layout");
_Static_assert(offsetof(GakuPluginMetadataV1, abiVersion) == 0, "metadata abiVersion");
_Static_assert(offsetof(GakuPluginMetadataV1, structSize) == 4, "metadata structSize");
_Static_assert(offsetof(GakuPluginMetadataV1, originalAuthor) == 8, "metadata originalAuthor");
_Static_assert(offsetof(GakuPluginMetadataV1, maintainerCount) == 16, "metadata maintainerCount");
_Static_assert(offsetof(GakuPluginMetadataV1, maintainers) == 24, "metadata maintainers");
_Static_assert(offsetof(GakuPluginMetadataV1, subVersion) == 32, "metadata subVersion");
_Static_assert(offsetof(GakuPluginMetadataV1, releaseChannel) == 40, "metadata releaseChannel");
_Static_assert(offsetof(GakuPluginMetadataV1, summary) == 48, "metadata summary");
_Static_assert(offsetof(GakuPluginMetadataV1, localizedSummaryCount) == 56, "metadata localizedSummaryCount");
_Static_assert(offsetof(GakuPluginMetadataV1, localizedSummaries) == 64, "metadata localizedSummaries");
_Static_assert(offsetof(GakuPluginMetadataV1, repositoryUrl) == 72, "metadata repositoryUrl");
_Static_assert(offsetof(GakuPluginMetadataV1, releaseUrl) == 80, "metadata releaseUrl");
_Static_assert(offsetof(GakuPluginMetadataV1, issuesUrl) == 88, "metadata issuesUrl");
_Static_assert(offsetof(GakuPluginMetadataV1, license) == 96, "metadata license");
_Static_assert(offsetof(GakuPluginMetadataV1, minLoaderVersion) == 104, "metadata minLoaderVersion");
_Static_assert(offsetof(GakuPluginMetadataV1, dependencyCount) == 112, "metadata dependencyCount");
_Static_assert(offsetof(GakuPluginMetadataV1, dependencies) == 120, "metadata dependencies");
_Static_assert(offsetof(GakuPluginMetadataV1, auxiliaryDllCount) == 128, "metadata auxiliaryDllCount");
_Static_assert(offsetof(GakuPluginMetadataV1, auxiliaryDlls) == 136, "metadata auxiliaryDlls");
_Static_assert(offsetof(GakuPluginMetadataV1, hasRevision) == 144, "metadata hasRevision");
_Static_assert(offsetof(GakuPluginMetadataV1, revision) == 148, "metadata revision");
_Static_assert(sizeof(GakuHostInfoV1) == 80, "host info v1 layout");
_Static_assert(offsetof(GakuHostInfoV1, abiVersion) == 0, "host info abiVersion");
_Static_assert(offsetof(GakuHostInfoV1, structSize) == 4, "host info structSize");
_Static_assert(offsetof(GakuHostInfoV1, pluginAbiVersion) == 8, "host info pluginAbiVersion");
_Static_assert(offsetof(GakuHostInfoV1, pluginCount) == 12, "host info pluginCount");
_Static_assert(offsetof(GakuHostInfoV1, loaderVersion) == 16, "host info loaderVersion");
_Static_assert(GAKU_PLUGINS_SUMMARY_V1_BASE_SIZE == 340, "plugin summary v1 base size");
_Static_assert(sizeof(GakuPluginSummaryV1) == 348, "plugin summary v1 layout");
_Static_assert(offsetof(GakuPluginSummaryV1, abiVersion) == 0, "plugin summary abiVersion");
_Static_assert(offsetof(GakuPluginSummaryV1, structSize) == 4, "plugin summary structSize");
_Static_assert(offsetof(GakuPluginSummaryV1, state) == 8, "plugin summary state");
_Static_assert(offsetof(GakuPluginSummaryV1, hasMetadata) == 12, "plugin summary hasMetadata");
_Static_assert(offsetof(GakuPluginSummaryV1, id) == 16, "plugin summary id");
_Static_assert(offsetof(GakuPluginSummaryV1, name) == 81, "plugin summary name");
_Static_assert(offsetof(GakuPluginSummaryV1, version) == 209, "plugin summary version");
_Static_assert(offsetof(GakuPluginSummaryV1, subVersion) == 273, "plugin summary subVersion");
_Static_assert(offsetof(GakuPluginSummaryV1, reservedPad) == 337, "plugin summary reservedPad");
_Static_assert(offsetof(GakuPluginSummaryV1, hasRevision) == 340, "plugin summary hasRevision");
_Static_assert(offsetof(GakuPluginSummaryV1, revision) == 344, "plugin summary revision");
_Static_assert(GAKU_PLUGIN_MANAGEMENT_VERSION == 1u, "plugin management service version");
_Static_assert(GAKU_PLUGIN_FILE_ENTRY_V1_BASE_SIZE == 856, "plugin file entry v1 base size");
_Static_assert(sizeof(GakuPluginFileEntryV1) == 864, "plugin file entry v1 layout");
_Static_assert(offsetof(GakuPluginFileEntryV1, state) == 8, "file entry state");
_Static_assert(offsetof(GakuPluginFileEntryV1, flags) == 12, "file entry flags");
_Static_assert(offsetof(GakuPluginFileEntryV1, dllFilename) == 16, "file entry dllFilename");
_Static_assert(offsetof(GakuPluginFileEntryV1, statusReason) == 597, "file entry statusReason");
_Static_assert(offsetof(GakuPluginFileEntryV1, reservedPad) == 853, "file entry reservedPad");
_Static_assert(offsetof(GakuPluginFileEntryV1, hasRevision) == 856, "file entry hasRevision");
_Static_assert(offsetof(GakuPluginFileEntryV1, revision) == 860, "file entry revision");
_Static_assert(sizeof(GakuPluginsServiceV1) == 32, "plugins service v1 layout");
_Static_assert(offsetof(GakuPluginsServiceV1, abiVersion) == 0, "plugins service abiVersion");
_Static_assert(offsetof(GakuPluginsServiceV1, structSize) == 4, "plugins service structSize");
_Static_assert(offsetof(GakuPluginsServiceV1, getHostInfo) == 8, "plugins service getHostInfo");
_Static_assert(offsetof(GakuPluginsServiceV1, findPlugin) == 16, "plugins service findPlugin");
_Static_assert(offsetof(GakuPluginsServiceV1, getPluginAt) == 24, "plugins service getPluginAt");

_Static_assert(GAKU_CAMERA_VERSION == 1u, "camera abi version");
_Static_assert(GAKU_CAMERA_AUTHORITY_VERSION == 1u, "camera authority abi version");
_Static_assert(sizeof(GakuCameraStateV1) == 64, "camera state v1 layout");
_Static_assert(sizeof(GakuCameraStateV1) % 8 == 0, "camera state v1 8B aligned");
_Static_assert(offsetof(GakuCameraStateV1, abiVersion) == 0, "camera state abiVersion");
_Static_assert(offsetof(GakuCameraStateV1, structSize) == 4, "camera state structSize");
_Static_assert(offsetof(GakuCameraStateV1, position) == 8, "camera state position");
_Static_assert(offsetof(GakuCameraStateV1, rotation) == 20, "camera state rotation");
_Static_assert(offsetof(GakuCameraStateV1, fov) == 36, "camera state fov");
_Static_assert(offsetof(GakuCameraStateV1, orthographicSize) == 40, "camera state orthographicSize");
_Static_assert(offsetof(GakuCameraStateV1, nearClipPlane) == 44, "camera state nearClipPlane");
_Static_assert(offsetof(GakuCameraStateV1, farClipPlane) == 48, "camera state farClipPlane");
_Static_assert(offsetof(GakuCameraStateV1, stateFlags) == 52, "camera state stateFlags");
_Static_assert(offsetof(GakuCameraStateV1, reserved) == 56, "camera state reserved");
_Static_assert(offsetof(GakuCameraStateV1, reserved2) == 60, "camera state reserved2");

_Static_assert(sizeof(GakuCameraServiceV1) == 64, "camera service v1 layout");
_Static_assert(offsetof(GakuCameraServiceV1, context) == 8, "camera service context");
_Static_assert(offsetof(GakuCameraServiceV1, isReady) == 16, "camera service isReady");
_Static_assert(offsetof(GakuCameraServiceV1, getMainCamera) == 24, "camera service getMainCamera");
_Static_assert(offsetof(GakuCameraServiceV1, isCameraAlive) == 32, "camera service isCameraAlive");
_Static_assert(offsetof(GakuCameraServiceV1, getTransform) == 40, "camera service getTransform");
_Static_assert(offsetof(GakuCameraServiceV1, readState) == 48, "camera service readState");
_Static_assert(offsetof(GakuCameraServiceV1, writeState) == 56, "camera service writeState");

_Static_assert(sizeof(GakuCameraProviderCallbacksV1) == 48, "camera provider callbacks v1 layout");
_Static_assert(offsetof(GakuCameraProviderCallbacksV1, providerId) == 8, "callbacks providerId");
_Static_assert(offsetof(GakuCameraProviderCallbacksV1, userData) == 16, "callbacks userData");
_Static_assert(offsetof(GakuCameraProviderCallbacksV1, onReleaseRequested) == 24, "callbacks onReleaseRequested");
_Static_assert(offsetof(GakuCameraProviderCallbacksV1, onAuthorityAvailable) == 32, "callbacks onAuthorityAvailable");
_Static_assert(offsetof(GakuCameraProviderCallbacksV1, onBeforeCameraRender) == 40, "callbacks onBeforeCameraRender");

_Static_assert(sizeof(GakuCameraDesiredStateV1) == 72, "camera desired state v1 layout");
_Static_assert(sizeof(GakuCameraDesiredStateV1) % 8 == 0, "camera desired state v1 8B aligned");
_Static_assert(offsetof(GakuCameraDesiredStateV1, resourceMask) == 8, "desired resourceMask");
_Static_assert(offsetof(GakuCameraDesiredStateV1, suppressMask) == 12, "desired suppressMask");
_Static_assert(offsetof(GakuCameraDesiredStateV1, position) == 16, "desired position");
_Static_assert(offsetof(GakuCameraDesiredStateV1, rotation) == 28, "desired rotation");
_Static_assert(offsetof(GakuCameraDesiredStateV1, fov) == 44, "desired fov");
_Static_assert(offsetof(GakuCameraDesiredStateV1, orthographicSize) == 48, "desired orthographicSize");
_Static_assert(offsetof(GakuCameraDesiredStateV1, nearClipPlane) == 52, "desired nearClipPlane");
_Static_assert(offsetof(GakuCameraDesiredStateV1, farClipPlane) == 56, "desired farClipPlane");
_Static_assert(offsetof(GakuCameraDesiredStateV1, stateFlags) == 60, "desired stateFlags");
_Static_assert(offsetof(GakuCameraDesiredStateV1, reserved) == 64, "desired reserved");
_Static_assert(offsetof(GakuCameraDesiredStateV1, reserved2) == 68, "desired reserved2");

_Static_assert(sizeof(GakuCameraAuthoritySnapshotV1) == 184, "camera authority snapshot v1 layout");
_Static_assert(sizeof(GakuCameraAuthoritySnapshotV1) % 8 == 0, "snapshot v1 8B aligned");
_Static_assert(offsetof(GakuCameraAuthoritySnapshotV1, epoch) == 8, "snapshot epoch");
_Static_assert(offsetof(GakuCameraAuthoritySnapshotV1, activeLeaseId) == 16, "snapshot activeLeaseId");
_Static_assert(offsetof(GakuCameraAuthoritySnapshotV1, pendingLeaseId) == 24, "snapshot pendingLeaseId");
_Static_assert(offsetof(GakuCameraAuthoritySnapshotV1, activeResourceMask) == 32, "snapshot activeResourceMask");
_Static_assert(offsetof(GakuCameraAuthoritySnapshotV1, activeLeaseState) == 36, "snapshot activeLeaseState");
_Static_assert(offsetof(GakuCameraAuthoritySnapshotV1, externalConflictCount) == 40, "snapshot externalConflictCount");
_Static_assert(offsetof(GakuCameraAuthoritySnapshotV1, hooksReady) == 44, "snapshot hooksReady");
_Static_assert(offsetof(GakuCameraAuthoritySnapshotV1, capabilityMask) == 48, "snapshot capabilityMask");
_Static_assert(offsetof(GakuCameraAuthoritySnapshotV1, reserved) == 52, "snapshot reserved");
_Static_assert(offsetof(GakuCameraAuthoritySnapshotV1, activeOwnerId) == 56, "snapshot activeOwnerId");
_Static_assert(offsetof(GakuCameraAuthoritySnapshotV1, pendingOwnerId) == 120, "snapshot pendingOwnerId");

_Static_assert(sizeof(GakuCameraAuthorityServiceV1) == 80, "camera authority service v1 layout");
_Static_assert(offsetof(GakuCameraAuthorityServiceV1, context) == 8, "authority context");
_Static_assert(offsetof(GakuCameraAuthorityServiceV1, registerProvider) == 16, "authority registerProvider");
_Static_assert(offsetof(GakuCameraAuthorityServiceV1, unregisterProvider) == 24, "authority unregisterProvider");
_Static_assert(offsetof(GakuCameraAuthorityServiceV1, acquireLease) == 32, "authority acquireLease");
_Static_assert(offsetof(GakuCameraAuthorityServiceV1, getLeaseState) == 40, "authority getLeaseState");
_Static_assert(offsetof(GakuCameraAuthorityServiceV1, confirmRelease) == 48, "authority confirmRelease");
_Static_assert(offsetof(GakuCameraAuthorityServiceV1, releaseLease) == 56, "authority releaseLease");
_Static_assert(offsetof(GakuCameraAuthorityServiceV1, submitState) == 64, "authority submitState");
_Static_assert(offsetof(GakuCameraAuthorityServiceV1, getSnapshot) == 72, "authority getSnapshot");

_Static_assert(GAKU_SHARED_HOOKS_VERSION == 1u, "shared hooks abi version");
_Static_assert(sizeof(GakuSharedHooksV1) == 64, "shared hooks v1 layout");
_Static_assert(offsetof(GakuSharedHooksV1, abiVersion) == 0, "shared hooks abiVersion");
_Static_assert(offsetof(GakuSharedHooksV1, structSize) == 4, "shared hooks structSize");
_Static_assert(offsetof(GakuSharedHooksV1, context) == 8, "shared hooks context");
_Static_assert(offsetof(GakuSharedHooksV1, acquireSwapChain) == 16, "shared hooks acquireSwapChain");
_Static_assert(offsetof(GakuSharedHooksV1, releaseSwapChain) == 24, "shared hooks releaseSwapChain");
_Static_assert(offsetof(GakuSharedHooksV1, registerLogObserver) == 32, "shared hooks registerLogObserver");
_Static_assert(offsetof(GakuSharedHooksV1, unregisterLogObserver) == 40, "shared hooks unregisterLogObserver");
_Static_assert(offsetof(GakuSharedHooksV1, registerInputCaptureProbe) == 48, "shared hooks registerInputCaptureProbe");
_Static_assert(offsetof(GakuSharedHooksV1, unregisterInputCaptureProbe) == 56, "shared hooks unregisterInputCaptureProbe");

_Static_assert(GAKU_RENDER_COORDINATION_VERSION == 1u, "render coordination abi version");
_Static_assert(GAKU_CAMERA_ROLE_UNKNOWN == 0u && GAKU_CAMERA_ROLE_NORMAL_MAIN == 1u &&
    GAKU_CAMERA_ROLE_XR_EYE_LEFT == 2u && GAKU_CAMERA_ROLE_XR_EYE_RIGHT == 3u &&
    GAKU_CAMERA_ROLE_OFFSCREEN_CAPTURE == 4u && GAKU_CAMERA_ROLE_UI_OVERLAY == 5u, "stable camera roles");
_Static_assert(sizeof(GakuRenderCoordinationCallbacksV1) == 64, "render coord callbacks v1 layout");
_Static_assert(sizeof(GakuRenderCoordinationCallbacksV1) % 8 == 0, "render coord callbacks 8B aligned");
_Static_assert(offsetof(GakuRenderCoordinationCallbacksV1, abiVersion) == 0, "render coord cb abiVersion");
_Static_assert(offsetof(GakuRenderCoordinationCallbacksV1, structSize) == 4, "render coord cb structSize");
_Static_assert(offsetof(GakuRenderCoordinationCallbacksV1, observerId) == 8, "render coord cb observerId");
_Static_assert(offsetof(GakuRenderCoordinationCallbacksV1, userData) == 16, "render coord cb userData");
_Static_assert(offsetof(GakuRenderCoordinationCallbacksV1, onBeginCameraPre) == 24, "render coord cb onBeginCameraPre");
_Static_assert(offsetof(GakuRenderCoordinationCallbacksV1, onBeginCameraPost) == 32, "render coord cb onBeginCameraPost");
_Static_assert(offsetof(GakuRenderCoordinationCallbacksV1, onEndCameraPost) == 40, "render coord cb onEndCameraPost");
_Static_assert(offsetof(GakuRenderCoordinationCallbacksV1, onBeforePushCameraState) == 48, "render coord cb onBeforePushCameraState");
_Static_assert(offsetof(GakuRenderCoordinationCallbacksV1, onAfterPushCameraState) == 56, "render coord cb onAfterPushCameraState");

_Static_assert(sizeof(GakuRenderCoordinationServiceV1) == 72, "render coord service v1 layout");
_Static_assert(offsetof(GakuRenderCoordinationServiceV1, context) == 8, "render coord service context");
_Static_assert(offsetof(GakuRenderCoordinationServiceV1, getCapabilities) == 16, "render coord service getCapabilities");
_Static_assert(offsetof(GakuRenderCoordinationServiceV1, registerCameraRole) == 24, "render coord service registerCameraRole");
_Static_assert(offsetof(GakuRenderCoordinationServiceV1, unregisterCameraRole) == 32, "render coord service unregisterCameraRole");
_Static_assert(offsetof(GakuRenderCoordinationServiceV1, getCameraRole) == 40, "render coord service getCameraRole");
_Static_assert(offsetof(GakuRenderCoordinationServiceV1, registerObserver) == 48, "render coord service registerObserver");
_Static_assert(offsetof(GakuRenderCoordinationServiceV1, unregisterObserver) == 56, "render coord service unregisterObserver");
_Static_assert(offsetof(GakuRenderCoordinationServiceV1, getEffectiveBaseView) == 64, "render coord service getEffectiveBaseView");

_Static_assert(GAKU_WEB_PANEL_VERSION == 1u, "web panel abi version");
_Static_assert(sizeof(GakuWebPanelAssetsV1) == 32, "web panel assets v1 layout");
_Static_assert(offsetof(GakuWebPanelAssetsV1, assetsDir) == 8, "web panel assetsDir");
_Static_assert(offsetof(GakuWebPanelAssetsV1, entryPath) == 16, "web panel entryPath");
_Static_assert(offsetof(GakuWebPanelAssetsV1, virtualHost) == 24, "web panel virtualHost");
_Static_assert(sizeof(GakuWebPanelServiceV1) == 72, "web panel service v1 layout");
_Static_assert(offsetof(GakuWebPanelServiceV1, context) == 8, "web panel context");
_Static_assert(offsetof(GakuWebPanelServiceV1, getAssets) == 16, "web panel getAssets");
_Static_assert(offsetof(GakuWebPanelServiceV1, handleMessage) == 56, "web panel handleMessage");
_Static_assert(offsetof(GakuWebPanelServiceV1, onShutdown) == 64, "web panel onShutdown");

_Static_assert(GAKU_SWING_PHYSICS_VERSION == 1u, "swing physics abi version");
_Static_assert(GAKU_SWING_MIN_TARGET_CAPACITY == 8u, "swing physics min target capacity");
_Static_assert(GAKU_SWING_TARGET_UNKNOWN == 0u && GAKU_SWING_TARGET_BURST == 1u &&
    GAKU_SWING_TARGET_MANAGED == 2u, "stable swing target kinds");
_Static_assert(GAKU_SWING_TARGET_MASK_ALL == 0u &&
    GAKU_SWING_TARGET_MASK_UNKNOWN == (1u << 0) &&
    GAKU_SWING_TARGET_MASK_BURST == (1u << 1) &&
    GAKU_SWING_TARGET_MASK_MANAGED == (1u << 2), "stable swing target kind masks");

_Static_assert(sizeof(GakuSwingTargetDescV1) == 24, "swing target desc v1 layout");
_Static_assert(sizeof(GakuSwingTargetDescV1) % 8 == 0, "swing target desc v1 8B aligned");
_Static_assert(offsetof(GakuSwingTargetDescV1, abiVersion) == 0, "swing target desc abiVersion");
_Static_assert(offsetof(GakuSwingTargetDescV1, structSize) == 4, "swing target desc structSize");
_Static_assert(offsetof(GakuSwingTargetDescV1, target) == 8, "swing target desc target");
_Static_assert(offsetof(GakuSwingTargetDescV1, targetKind) == 16, "swing target desc targetKind");
_Static_assert(offsetof(GakuSwingTargetDescV1, flags) == 20, "swing target desc flags");

_Static_assert(sizeof(GakuSwingPoseInjectorV1) == 56, "swing pose injector v1 layout");
_Static_assert(sizeof(GakuSwingPoseInjectorV1) % 8 == 0, "swing pose injector v1 8B aligned");
_Static_assert(offsetof(GakuSwingPoseInjectorV1, abiVersion) == 0, "swing injector abiVersion");
_Static_assert(offsetof(GakuSwingPoseInjectorV1, structSize) == 4, "swing injector structSize");
_Static_assert(offsetof(GakuSwingPoseInjectorV1, injectorId) == 8, "swing injector injectorId");
_Static_assert(offsetof(GakuSwingPoseInjectorV1, userData) == 16, "swing injector userData");
_Static_assert(offsetof(GakuSwingPoseInjectorV1, target) == 24, "swing injector target");
_Static_assert(offsetof(GakuSwingPoseInjectorV1, targetKindMask) == 32, "swing injector targetKindMask");
_Static_assert(offsetof(GakuSwingPoseInjectorV1, flags) == 36, "swing injector flags");
_Static_assert(offsetof(GakuSwingPoseInjectorV1, onBeforeProcessAnimation) == 40, "swing injector before");
_Static_assert(offsetof(GakuSwingPoseInjectorV1, onAfterProcessAnimation) == 48, "swing injector after");

_Static_assert(sizeof(GakuSwingSolverV1) == 48, "swing solver v1 layout");
_Static_assert(sizeof(GakuSwingSolverV1) % 8 == 0, "swing solver v1 8B aligned");
_Static_assert(offsetof(GakuSwingSolverV1, abiVersion) == 0, "swing solver abiVersion");
_Static_assert(offsetof(GakuSwingSolverV1, structSize) == 4, "swing solver structSize");
_Static_assert(offsetof(GakuSwingSolverV1, solverId) == 8, "swing solver solverId");
_Static_assert(offsetof(GakuSwingSolverV1, userData) == 16, "swing solver userData");
_Static_assert(offsetof(GakuSwingSolverV1, target) == 24, "swing solver target");
_Static_assert(offsetof(GakuSwingSolverV1, targetKindMask) == 32, "swing solver targetKindMask");
_Static_assert(offsetof(GakuSwingSolverV1, flags) == 36, "swing solver flags");
_Static_assert(offsetof(GakuSwingSolverV1, onProcessAnimation) == 40, "swing solver onProcessAnimation");

_Static_assert(sizeof(GakuSwingPhysicsSnapshotV1) == 48, "swing physics snapshot v1 layout");
_Static_assert(sizeof(GakuSwingPhysicsSnapshotV1) % 8 == 0, "swing physics snapshot v1 8B aligned");
_Static_assert(offsetof(GakuSwingPhysicsSnapshotV1, abiVersion) == 0, "swing snapshot abiVersion");
_Static_assert(offsetof(GakuSwingPhysicsSnapshotV1, structSize) == 4, "swing snapshot structSize");
_Static_assert(offsetof(GakuSwingPhysicsSnapshotV1, capabilityMask) == 8, "swing snapshot capabilityMask");
_Static_assert(offsetof(GakuSwingPhysicsSnapshotV1, acquiredTargetCount) == 12, "swing snapshot acquiredTargetCount");
_Static_assert(offsetof(GakuSwingPhysicsSnapshotV1, burstTargetCount) == 16, "swing snapshot burstTargetCount");
_Static_assert(offsetof(GakuSwingPhysicsSnapshotV1, managedTargetCount) == 20, "swing snapshot managedTargetCount");
_Static_assert(offsetof(GakuSwingPhysicsSnapshotV1, poseInjectorCount) == 24, "swing snapshot poseInjectorCount");
_Static_assert(offsetof(GakuSwingPhysicsSnapshotV1, solverCount) == 28, "swing snapshot solverCount");
_Static_assert(offsetof(GakuSwingPhysicsSnapshotV1, dispatchCount) == 32, "swing snapshot dispatchCount");
_Static_assert(offsetof(GakuSwingPhysicsSnapshotV1, solverBypassCount) == 40, "swing snapshot solverBypassCount");

_Static_assert(sizeof(GakuSwingPhysicsServiceV1) == 80, "swing physics service v1 layout");
_Static_assert(sizeof(GakuSwingPhysicsServiceV1) % 8 == 0, "swing physics service v1 8B aligned");
_Static_assert(offsetof(GakuSwingPhysicsServiceV1, abiVersion) == 0, "swing service abiVersion");
_Static_assert(offsetof(GakuSwingPhysicsServiceV1, structSize) == 4, "swing service structSize");
_Static_assert(offsetof(GakuSwingPhysicsServiceV1, context) == 8, "swing service context");
_Static_assert(offsetof(GakuSwingPhysicsServiceV1, getCapabilities) == 16, "swing service getCapabilities");
_Static_assert(offsetof(GakuSwingPhysicsServiceV1, acquireTarget) == 24, "swing service acquireTarget");
_Static_assert(offsetof(GakuSwingPhysicsServiceV1, releaseTarget) == 32, "swing service releaseTarget");
_Static_assert(offsetof(GakuSwingPhysicsServiceV1, registerPoseInjector) == 40, "swing service registerPoseInjector");
_Static_assert(offsetof(GakuSwingPhysicsServiceV1, unregisterPoseInjector) == 48, "swing service unregisterPoseInjector");
_Static_assert(offsetof(GakuSwingPhysicsServiceV1, registerSolver) == 56, "swing service registerSolver");
_Static_assert(offsetof(GakuSwingPhysicsServiceV1, unregisterSolver) == 64, "swing service unregisterSolver");
_Static_assert(offsetof(GakuSwingPhysicsServiceV1, getSnapshot) == 72, "swing service getSnapshot");

_Static_assert(GAKU_SWING_POLICY_VERSION == 1u, "swing policy abi version");
_Static_assert(GAKU_SWING_POLICY_MAX_SLOTS == 16u, "swing policy max slots");
_Static_assert(GAKU_SWING_POLICY_MAX_BINDING_BYTES == 4096u, "swing policy max binding bytes");
_Static_assert(sizeof(GakuSwingSlotTargetV1) == 32, "swing slot target v1 layout");
_Static_assert(sizeof(GakuSwingSlotTargetV1) % 8 == 0, "swing slot target v1 8B aligned");
_Static_assert(offsetof(GakuSwingSlotTargetV1, listKey) == 8, "swing slot listKey");
_Static_assert(offsetof(GakuSwingSlotTargetV1, bindingData) == 16, "swing slot bindingData");
_Static_assert(offsetof(GakuSwingSlotTargetV1, bindingSize) == 24, "swing slot bindingSize");
_Static_assert(offsetof(GakuSwingSlotTargetV1, bindingKind) == 28, "swing slot bindingKind");
_Static_assert(sizeof(GakuSwingPolicyRequestV1) == 48, "swing policy request v1 layout");
_Static_assert(sizeof(GakuSwingPolicyRequestV1) % 8 == 0, "swing policy request v1 8B aligned");
_Static_assert(offsetof(GakuSwingPolicyRequestV1, seekGeneration) == 24, "swing policy request seekGeneration");
_Static_assert(offsetof(GakuSwingPolicyRequestV1, slots) == 32, "swing policy request slots");
_Static_assert(offsetof(GakuSwingPolicyRequestV1, slotCount) == 40, "swing policy request slotCount");
_Static_assert(sizeof(GakuSwingEffectivePolicyV1) == 56, "swing effective policy v1 layout");
_Static_assert(sizeof(GakuSwingEffectivePolicyV1) % 8 == 0, "swing effective policy v1 8B aligned");
_Static_assert(offsetof(GakuSwingEffectivePolicyV1, policyRevision) == 8, "swing effective policyRevision");
_Static_assert(offsetof(GakuSwingEffectivePolicyV1, seekGeneration) == 32, "swing effective seekGeneration");
_Static_assert(offsetof(GakuSwingEffectivePolicyV1, slots) == 40, "swing effective slots");
_Static_assert(offsetof(GakuSwingEffectivePolicyV1, slotCount) == 48, "swing effective slotCount");
_Static_assert(offsetof(GakuSwingEffectivePolicyV1, hasActiveLease) == 52, "swing effective hasActiveLease");
_Static_assert(sizeof(GakuSwingRuntimeStatsV1) == 88, "swing runtime stats v1 layout");
_Static_assert(sizeof(GakuSwingRuntimeStatsV1) % 8 == 0, "swing runtime stats v1 8B aligned");
_Static_assert(offsetof(GakuSwingRuntimeStatsV1, matches) == 32, "swing runtime stats matches");
_Static_assert(offsetof(GakuSwingRuntimeStatsV1, duplicates) == 80, "swing runtime stats duplicates");
_Static_assert(sizeof(GakuSwingPolicyProviderCallbacksV1) == 48, "swing policy provider callbacks v1 layout");
_Static_assert(sizeof(GakuSwingPolicySnapshotV1) == 184, "swing policy snapshot v1 layout");
_Static_assert(sizeof(GakuSwingPolicyServiceV1) == 96, "swing policy service v1 layout");
_Static_assert(offsetof(GakuSwingPolicyServiceV1, getRuntimeStats) == 88, "swing policy service getRuntimeStats");

int main(void) {
    if (strcmp(GAKU_LOADER_API_VERSION_STRING, "0.3.0") != 0) {
        return 1;
    }
    return GAKU_ABI_VERSION == 1u ? 0 : 1;
}
