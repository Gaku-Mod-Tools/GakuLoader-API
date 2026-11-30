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
#include "GakuWebPanel.h"

#include <string_view>

static_assert(GAKU_LOADER_API_VERSION_MAJOR == 0u);
static_assert(GAKU_LOADER_API_VERSION_MINOR == 1u);
static_assert(GAKU_LOADER_API_VERSION_PATCH == 0u);
static_assert(GAKU_LOADER_API_PREVIEW == 1);
static_assert(std::string_view(GAKU_LOADER_API_VERSION_STRING) == "0.1.0");
static_assert(GAKU_ABI_VERSION == 1u);
static_assert(GAKU_CAMERA_VERSION == 1u);
static_assert(GAKU_CAMERA_AUTHORITY_VERSION == 1u);
static_assert(sizeof(GakuCameraStateV1) == 64);
static_assert(sizeof(GakuCameraDesiredStateV1) == 72);
static_assert(sizeof(GakuCameraAuthoritySnapshotV1) == 184);
static_assert(GAKU_RENDER_COORDINATION_VERSION == 1u);
static_assert(sizeof(GakuRenderCoordinationCallbacksV1) == 64);
static_assert(sizeof(GakuRenderCoordinationServiceV1) == 72);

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
