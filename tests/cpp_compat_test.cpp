#include "GakuApiVersion.h"
#include "GakuPlugin.h"
#include "GakuPluginMetadata.h"
#include "GakuPaths.h"
#include "GakuPaths.hpp"
#include "GakuLanguage.h"
#include "GakuLifecycle.h"
#include "GakuFileDrop.h"
#include "GakuProcessLifetimeHooks.h"
#include "GakuCamera.h"
#include "GakuCameraAuthority.h"
#include "GakuSharedHooks.h"
#include "GakuRenderCoordination.h"
#include "GakuShadowPass.h"
#include "GakuSwingPhysics.h"
#include "GakuSwingPolicy.h"
#include "GakuWebPanel.h"

#include <string_view>

static_assert(GAKU_LOADER_API_VERSION_MAJOR == 0u);
static_assert(GAKU_LOADER_API_VERSION_MINOR == 3u);
static_assert(GAKU_LOADER_API_VERSION_PATCH == 0u);
static_assert(GAKU_LOADER_API_PREVIEW == 1);
static_assert(std::string_view(GAKU_LOADER_API_VERSION_STRING) == "0.3.0");
static_assert(GAKU_ABI_VERSION == 1u);
static_assert(GAKU_CAMERA_VERSION == 1u);
static_assert(GAKU_CAMERA_AUTHORITY_VERSION == 1u);
static_assert(sizeof(GakuCameraStateV1) == 64);
static_assert(sizeof(GakuCameraDesiredStateV1) == 72);
static_assert(sizeof(GakuCameraAuthoritySnapshotV1) == 184);
static_assert(GAKU_RENDER_COORDINATION_VERSION == 1u);
static_assert(sizeof(GakuRenderCoordinationCallbacksV1) == 64);
static_assert(sizeof(GakuRenderCoordinationServiceV1) == 72);
static_assert(GAKU_SWING_PHYSICS_VERSION == 1u);
static_assert(std::string_view(GAKU_SERVICE_SWING_PHYSICS) == "gakuloader.swing-physics");
static_assert(sizeof(GakuSwingTargetDescV1) == 24);
static_assert(sizeof(GakuSwingPoseInjectorV1) == 56);
static_assert(sizeof(GakuSwingSolverV1) == 48);
static_assert(sizeof(GakuSwingPhysicsSnapshotV1) == 48);
static_assert(sizeof(GakuSwingPhysicsServiceV1) == 80);
static_assert(GAKU_SWING_POLICY_VERSION == 1u);
static_assert(std::string_view(GAKU_SERVICE_SWING_POLICY) == "gakuloader.swing-policy");
static_assert(sizeof(GakuSwingSlotTargetV1) == 32);
static_assert(sizeof(GakuSwingPolicyRequestV1) == 48);
static_assert(sizeof(GakuSwingEffectivePolicyV1) == 56);
static_assert(sizeof(GakuSwingRuntimeStatsV1) == 88);
static_assert(sizeof(GakuSwingPolicyProviderCallbacksV1) == 48);
static_assert(sizeof(GakuSwingPolicySnapshotV1) == 184);
static_assert(sizeof(GakuSwingPolicyServiceV1) == 96);

int main() {
    GakuPathsV1 paths{};
    if (GakuPaths::Query(nullptr, paths) != GAKU_E_INVALID_ARGUMENT) {
        return 1;
    }
    std::wstring wide;
    if (GakuPaths::FromUtf8("plugins/test", wide) != GAKU_OK) {
        return 2;
    }
    return 0;
}
