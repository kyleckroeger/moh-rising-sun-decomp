// AI-assisted partial reconstruction from GR8E69. See docs/Camera.md.
#if defined(DECOMP_COMPARE)
#include "Camera.h"

static inline void RotateBasis(CMatrix &matrix, const CVector3 &axis, float angle) {
    CMatrix storage;
    CMatrix &rotation = storage;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CVector3 saved = matrix.GetPos();
    matrix.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    rotation.BuildRot(axis, angle);
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(rotation, CMatrix::s_TempMat);
    matrix.SetPos(saved);
}

void CCamera::Pitch(float angle) {
    RotateBasis(localToWorld, CVector3(1.0f, 0.0f, 0.0f), -angle);
    worldToClipValid = worldToCameraValid = 0;
}

void CCamera::Roll(float angle) {
    RotateBasis(localToWorld, CVector3(0.0f, 1.0f, 0.0f), -angle);
    worldToClipValid = worldToCameraValid = 0;
}

void CCamera::Yaw(float angle) {
    RotateBasis(localToWorld, CVector3(0.0f, 0.0f, 1.0f), -angle);
    worldToClipValid = worldToCameraValid = 0;
}
#endif
