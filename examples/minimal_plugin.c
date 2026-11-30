// SPDX-License-Identifier: MIT
//
// Minimal GakuLoader-API C11 plugin example.

#include "GakuApiVersion.h"
#include "GakuPlugin.h"
#include "GakuCamera.h"
#include <stddef.h>
#include <string.h>

typedef struct MinimalPluginState {
    GakuHostApi host;
    GakuLogService log;
    GakuCameraServiceV1 camera;
    uint32_t hasLog;
    uint32_t hasCamera;
    uint32_t loggedOnce;
} MinimalPluginState;

static MinimalPluginState g_state;

static GakuStatus MinimalActivate(const GakuHostApi* host, void** pluginState) {
    if (!host || !pluginState) {
        return GAKU_E_INVALID_ARGUMENT;
    }
    if (host->abiVersion != GAKU_ABI_VERSION || host->structSize < sizeof(GakuHostApi) ||
        !host->queryService) {
        return GAKU_E_VERSION;
    }

    memset(&g_state, 0, sizeof(g_state));
    g_state.host = *host;

    if (host->queryService(host->hostContext, GAKU_SERVICE_LOG, GAKU_SERVICE_VERSION,
                           sizeof(g_state.log), &g_state.log) == GAKU_OK) {
        g_state.hasLog = 1u;
        if (g_state.log.write) {
            g_state.log.write(g_state.log.context, GAKU_LOG_INFO,
                "MinimalPlugin activated (GakuLoader-API " GAKU_LOADER_API_VERSION_STRING ")");
        }
    }

    if (host->queryService(host->hostContext, GAKU_SERVICE_CAMERA, GAKU_CAMERA_VERSION,
                           sizeof(g_state.camera), &g_state.camera) == GAKU_OK) {
        g_state.hasCamera = 1u;
    }

    *pluginState = &g_state;
    return GAKU_OK;
}

static void MinimalOnTick(void* pluginState, float deltaTime) {
    MinimalPluginState* state = (MinimalPluginState*)pluginState;
    void* mainCamera = NULL;
    GakuCameraStateV1 snapshot;
    (void)deltaTime;

    if (!state || !state->hasCamera || !state->camera.isReady ||
        !state->camera.isReady(state->camera.context)) {
        return;
    }

    if (!state->camera.getMainCamera || !state->camera.readState) {
        return;
    }
    if (state->camera.getMainCamera(state->camera.context, &mainCamera) != GAKU_OK ||
        !mainCamera) {
        return;
    }

    memset(&snapshot, 0, sizeof(snapshot));
    if (state->camera.readState(state->camera.context, mainCamera,
                                (uint32_t)sizeof(snapshot), &snapshot) == GAKU_OK) {
        if (!state->loggedOnce && state->hasLog && state->log.write) {
            state->loggedOnce = 1u;
            state->log.write(state->log.context, GAKU_LOG_INFO,
                "MinimalPlugin observed main camera snapshot.");
        }
    }
}

static void MinimalShutdown(void* pluginState) {
    MinimalPluginState* state = (MinimalPluginState*)pluginState;
    if (!state) {
        return;
    }
    memset(state, 0, sizeof(*state));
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
    output->id = "example.minimal-camera-reader";
    output->name = "Minimal Camera Reader";
    output->version = "0.1.0";
    output->activate = MinimalActivate;
    output->onRuntimeReady = NULL;
    output->onTick = MinimalOnTick;
    output->onActorTick = NULL;
    output->onDesktopUi = NULL;
    output->shutdown = MinimalShutdown;
    return GAKU_OK;
}
