// CCamera::AttemptUpdate refreshes stale matrices, moves its four sweep entries to the position
// and publishes the world-to-camera matrix and the position to their globals.
#include "Camera.h"

extern CVector3 g_CameraPosition;
extern CMatrix g_WorldToCamera;

void CCamera::AttemptUpdate(float) {
    if (!worldToCameraValid)
        UpdateWorldToCamera();
    if (!cameraToClipValid)
        UpdateCameraToClip();
    if (!worldToClipValid)
        UpdateWorldToClip();
    CVector3 position;
    GetPosition(position);
    if (extentMinX)
        extentMinX->value = position.x;
    if (extentMinY)
        extentMinY->value = position.y;
    if (extentMaxX)
        extentMaxX->value = position.x;
    if (extentMaxY)
        extentMaxY->value = position.y;
    g_WorldToCamera = worldToCamera;
    g_CameraPosition = position;
}
