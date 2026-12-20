// AI-assisted reconstruction from GR8E69. See docs/Camera.md.
#include "Camera.h"

// The axis and cache invalidation are local to the camera rotation.
template <int X, int Y, int Z>
static inline void TurnCamera(CCamera &camera, float angle) {
    const CVector3 &axis = CVector3(X, Y, Z);
    CMatrix &matrix = camera.localToWorld;
    CMatrix storage;
    CMatrix &rotation = storage;
    int valid = 0;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CVector3 saved = matrix.GetPos();
    matrix.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    rotation.BuildRot(axis, angle);
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(rotation, CMatrix::s_TempMat);
    matrix.SetPos(saved);
    camera.worldToClipValid = camera.worldToCameraValid = valid;
}

void CCamera::Pitch(float angle) {
    TurnCamera<1, 0, 0>(*this, -angle);
}

void CCamera::Roll(float angle) {
    TurnCamera<0, 1, 0>(*this, -angle);
}

void CCamera::Yaw(float angle) {
    TurnCamera<0, 0, 1>(*this, -angle);
}
