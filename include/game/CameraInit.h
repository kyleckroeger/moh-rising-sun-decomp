// AI-assisted GR8E69 reconstruction. See docs/Camera.md and docs/research/player-lifecycle.md.
// Derived from PlayerConstructor.cpp with CC0 Frontline research by kyleckroeger and contributors.
#ifndef GAME_CAMERA_INIT_H
#define GAME_CAMERA_INIT_H
#include "Camera.h"
#include "StartupStorage.h"

extern const char nodeTable[] __asm__("_vt.10ISceneNode");
extern const char observerTable[] __asm__("_vt.9IObserver");
extern const char cameraTable[] __asm__("_vt.7CCamera");

// These stores initialize the camera prefix inside existing screen or player storage.
template <class T> static inline T &CameraMember(void *storage, unsigned int offset) {
    return *(T *)((char *)storage + offset);
}

static inline void InitNode(void *storage) {
    CameraMember<const char *>(storage, 0) = observerTable;
    CameraMember<int>(storage, 4) = 0;
    CameraMember<ObserverLinkBase>(storage, 8).next = 0;
    CameraMember<ObserverLinkBase>(storage, 8).prev = 0;
    CameraMember<ObserverLink>(storage, 8).owner = (IObserver *)storage;
    CameraMember<int>(storage, 0x14) = 0;
    CameraMember<int>(storage, 0x18) = 0;
    CameraMember<int>(storage, 0x1c) = 0;
    CameraMember<int>(storage, 0x20) = 0;
    CameraMember<int>(storage, 0x24) = 0;
    CameraMember<int>(storage, 0x28) = 0;
    CameraMember<int>(storage, 0x2c) = 0;
    CameraMember<int>(storage, 0x30) = 0;
    CameraMember<int>(storage, 0x34) = 0;
    CameraMember<const char *>(storage, 0) = nodeTable;
}

static inline CMatrix &InitMatrix(CMatrix &m) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    return m;
}

static inline void InitMatrix() {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
}

static inline void InitCamera(CCamera &camera) {
    InitNode(&camera);
    CameraMember<const char *>(&camera, 0) = cameraTable;
    camera.nearClip = 0.001f;
    camera.farClip = 1000.0f;
    camera.projectionX = camera.projectionY = 0.5f;
    InitMatrix(camera.localToWorld).GetSlot(0);
    InitMatrix(camera.worldToCamera).GetSlot(0);
    InitMatrix();
    InitMatrix();
    camera.worldToCameraValid = 1;
    camera.cameraToClipValid = 0;
    camera.worldToClipValid = 0;
    camera.field_160 = 1;
    new (StartupStorage(camera.frustum)) CFrustum;
    camera.script = 0;
}

#endif
