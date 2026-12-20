// AI-assisted reconstruction from GR8E69; see docs/Camera.md.
#include "Camera.h"
#include "Screen.h"
#include <math.h>
static inline void Normalize(CVector3 &v, bool xy = false) {
    float length = sqrtf(xy ? v.x * v.x + v.y * v.y : v.x * v.x + v.y * v.y + v.z * v.z);
    if (length != 0.0f) {
        float inverse = 1.0f / length;
        v.x *= inverse;
        v.y *= inverse;
        v.z *= inverse;
    }
}

void CFrustum::Set(const CCamera &camera, CScreen &, CViewport &) {
    // Preserve the unordered branch in the projection comparison.
    float limit = !(camera.projectionX <= camera.projectionY) ? camera.projectionX : camera.projectionY;
    planes[0].normal.Set(0.0f, -1.0f, 0.0f);
    planes[0].distance = -camera.nearClip;
    planes[1].normal.Set(0.0f, 1.0f, 0.0f);
    planes[1].distance = camera.farClip;
    planes[2].normal.Set(-1.0f, -limit, 0.0f);
    Normalize(planes[2].normal, true);
    planes[2].distance = 0.0f;
    planes[3].normal.Set(1.0f, -limit, 0.0f);
    Normalize(planes[3].normal, true);
    planes[3].distance = 0.0f;
    planes[4].normal.Set(0.0f, -limit, 1.0f);
    Normalize(planes[4].normal);
    planes[4].distance = 0.0f;
    planes[5].normal.Set(0.0f, -limit, -1.0f);
    Normalize(planes[5].normal);
    planes[5].distance = 0.0f;
    // The outer planes use the signed screen dimensions and the 2047.9375 limit.
    float x = camera.projectionX * 2.0f * 2047.9375f / (int)CScreen::m_sWidth;
    float y = camera.projectionY * 2.0f * 2047.9375f / CScreen::m_sHeight;
    planes[6].normal.Set(-1.0f, -x, 0.0f);
    Normalize(planes[6].normal, true);
    planes[6].distance = 0.0f;
    planes[7].normal.Set(1.0f, -x, 0.0f);
    Normalize(planes[7].normal, true);
    planes[7].distance = 0.0f;
    planes[8].normal.Set(0.0f, -y, 1.0f);
    Normalize(planes[8].normal);
    planes[8].distance = 0.0f;
    planes[9].normal.Set(0.0f, -y, -1.0f);
    Normalize(planes[9].normal);
    planes[9].distance = 0.0f;
}
