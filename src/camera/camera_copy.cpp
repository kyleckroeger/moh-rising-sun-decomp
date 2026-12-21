// AI-assisted GR8E69 reconstruction. See docs/research/animation-render-tails.md.
#include "CameraConstruction.h"

CCamera::CCamera(const CCamera &other)
    : nearClip(other.nearClip), farClip(other.farClip),
      projectionX(other.projectionX), projectionY(other.projectionY),
      localToWorld(other.localToWorld), worldToCamera(other.worldToCamera),
      cameraToClip(other.cameraToClip), perspective(other.perspective), field_160(1) {
    script = 0;
    worldToCameraValid = 0;
    cameraToClipValid = 0;
}
