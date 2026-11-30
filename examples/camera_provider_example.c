// SPDX-License-Identifier: MIT
//
// GakuLoader-API 0.1.0 (Developer Preview) Camera Authority provider example.

#include "GakuApiVersion.h"
#include "GakuPlugin.h"
#include "GakuCamera.h"
#include "GakuCameraAuthority.h"
#include <stddef.h>
#include <string.h>

typedef struct ExampleCameraProvider {
    GakuHostApi host;
    GakuCameraServiceV1 camera;
    GakuCameraAuthorityServiceV1 authority;
    uint32_t hasCamera;
    uint32_t hasAuthority;
    uint32_t registered;
    uint64_t activeLeaseId;
    uint32_t activeLeaseState;
    uint64_t epoch;
    uint32_t wantsControl;
} ExampleCameraProvider;

static ExampleCameraProvider g_provider;

static void GAKU_CALL OnReleaseRequested(void* userData, uint64_t leaseId, uint32_t releaseMode) {
    ExampleCameraProvider* self = (ExampleCameraProvider*)userData;
    (void)releaseMode;
    if (!self || !self->hasAuthority) {
        return;
    }
    self->wantsControl = 0u;
    if (self->activeLeaseId == leaseId) {
        self->activeLeaseId = 0u;
        self->activeLeaseState = GAKU_CAMERA_LEASE_REVOKED;
    }
    if (self->authority.confirmRelease) {
        (void)self->authority.confirmRelease(self->authority.context, leaseId, GAKU_OK);
    }
}

static void GAKU_CALL OnAuthorityAvailable(void* userData, uint64_t epoch) {
    ExampleCameraProvider* self = (ExampleCameraProvider*)userData;
    if (!self) {
        return;
    }
    self->epoch = epoch;
}

static void GAKU_CALL OnBeforeCameraRender(void* userData, uint64_t leaseId, void* camera) {
    ExampleCameraProvider* self = (ExampleCameraProvider*)userData;
    GakuCameraDesiredStateV1 desired;
    (void)camera;

    if (!self || !self->hasAuthority || !self->authority.submitState) {
        return;
    }
    if (!self->wantsControl || self->activeLeaseId != leaseId) {
        return;
    }

    memset(&desired, 0, sizeof(desired));
    desired.abiVersion = GAKU_CAMERA_AUTHORITY_VERSION;
    desired.structSize = (uint32_t)sizeof(desired);
    desired.resourceMask = GAKU_CAMERA_RES_POSE | GAKU_CAMERA_RES_LENS;
    desired.suppressMask = GAKU_CAMERA_RES_FOCUS | GAKU_CAMERA_RES_CINEMACHINE;
    desired.position[0] = 0.0f;
    desired.position[1] = 1.45f;
    desired.position[2] = -2.5f;
    desired.rotation[3] = 1.0f;
    desired.fov = 38.0f;

    (void)self->authority.submitState(self->authority.context, leaseId, &desired);
}

static GakuStatus ProviderActivate(const GakuHostApi* host, void** pluginState) {
    if (!host || !pluginState) {
        return GAKU_E_INVALID_ARGUMENT;
    }
    if (host->abiVersion != GAKU_ABI_VERSION || host->structSize < sizeof(GakuHostApi) ||
        !host->queryService) {
        return GAKU_E_VERSION;
    }

    memset(&g_provider, 0, sizeof(g_provider));
    g_provider.host = *host;

    if (host->queryService(host->hostContext, GAKU_SERVICE_CAMERA, GAKU_CAMERA_VERSION,
                           sizeof(g_provider.camera), &g_provider.camera) == GAKU_OK) {
        g_provider.hasCamera = 1u;
    }
    if (host->queryService(host->hostContext, GAKU_SERVICE_CAMERA_AUTHORITY,
                           GAKU_CAMERA_AUTHORITY_VERSION,
                           sizeof(g_provider.authority), &g_provider.authority) == GAKU_OK) {
        g_provider.hasAuthority = 1u;
    }

    *pluginState = &g_provider;
    return GAKU_OK;
}

static void ProviderOnTick(void* pluginState, float deltaTime) {
    ExampleCameraProvider* self = (ExampleCameraProvider*)pluginState;
    void* mainCamera = NULL;
    GakuCameraAuthoritySnapshotV1 snapshot;
    (void)deltaTime;

    if (!self || !self->hasCamera || !self->hasAuthority) {
        return;
    }
    if (!self->camera.isReady || !self->camera.isReady(self->camera.context)) {
        return;
    }

    if (!self->registered && self->authority.registerProvider) {
        GakuCameraProviderCallbacksV1 callbacks;
        memset(&callbacks, 0, sizeof(callbacks));
        callbacks.abiVersion = GAKU_CAMERA_AUTHORITY_VERSION;
        callbacks.structSize = (uint32_t)sizeof(callbacks);
        callbacks.providerId = "example.camera-provider";
        callbacks.userData = self;
        callbacks.onReleaseRequested = OnReleaseRequested;
        callbacks.onAuthorityAvailable = OnAuthorityAvailable;
        callbacks.onBeforeCameraRender = OnBeforeCameraRender;
        if (self->authority.registerProvider(self->authority.context, &callbacks) == GAKU_OK) {
            self->registered = 1u;
        }
    }

    if (self->authority.getSnapshot) {
        memset(&snapshot, 0, sizeof(snapshot));
        if (self->authority.getSnapshot(self->authority.context,
                                        (uint32_t)sizeof(snapshot), &snapshot) == GAKU_OK) {
            self->epoch = snapshot.epoch;
        }
    }

    if (self->wantsControl && self->activeLeaseId == 0u && self->authority.acquireLease &&
        self->camera.getMainCamera &&
        self->camera.getMainCamera(self->camera.context, &mainCamera) == GAKU_OK && mainCamera) {
        (void)self->authority.acquireLease(
            self->authority.context,
            mainCamera,
            GAKU_CAMERA_RES_POSE | GAKU_CAMERA_RES_LENS | GAKU_CAMERA_RES_FOCUS | GAKU_CAMERA_RES_CINEMACHINE,
            GAKU_CAMERA_ACQUIRE_REQUEST_HANDOFF,
            &self->activeLeaseId,
            &self->activeLeaseState,
            &self->epoch);
    }

    if (!self->wantsControl && self->activeLeaseId != 0u && self->authority.releaseLease) {
        (void)self->authority.releaseLease(
            self->authority.context, self->activeLeaseId, GAKU_CAMERA_RELEASE_RESTORE_NATIVE);
        self->activeLeaseId = 0u;
        self->activeLeaseState = GAKU_CAMERA_LEASE_REVOKED;
    }
}

static void ProviderShutdown(void* pluginState) {
    ExampleCameraProvider* self = (ExampleCameraProvider*)pluginState;
    if (!self) {
        return;
    }
    if (self->hasAuthority) {
        if (self->activeLeaseId != 0u && self->authority.releaseLease) {
            (void)self->authority.releaseLease(
                self->authority.context, self->activeLeaseId, GAKU_CAMERA_RELEASE_RESTORE_NATIVE);
        }
        if (self->registered && self->authority.unregisterProvider) {
            (void)self->authority.unregisterProvider(self->authority.context);
        }
    }
    memset(self, 0, sizeof(*self));
}

GAKU_PLUGIN_EXPORT GakuStatus GakuPlugin_Query(
    uint32_t requestedAbi, uint32_t outputSize, GakuPluginDescriptor* output) {
    if (requestedAbi != GAKU_ABI_VERSION) {
        return GAKU_E_VERSION;
    }
    if (!output) {
        return GAKU_E_INVALID_ARGUMENT;
    }
    if (outputSize < sizeof(GakuPluginDescriptor)) {
        return GAKU_E_SIZE;
    }

    output->abiVersion = GAKU_ABI_VERSION;
    output->structSize = (uint32_t)sizeof(GakuPluginDescriptor);
    output->id = "example.camera-provider";
    output->name = "Example Camera Authority Provider";
    output->version = "0.1.0";
    output->activate = ProviderActivate;
    output->onRuntimeReady = NULL;
    output->onTick = ProviderOnTick;
    output->onActorTick = NULL;
    output->onDesktopUi = NULL;
    output->shutdown = ProviderShutdown;
    return GAKU_OK;
}
