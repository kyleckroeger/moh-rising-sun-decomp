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

static inline CVector3 Right() { return CVector3(1.0f, 0.0f, 0.0f); }
static inline CVector3 Front() { return CVector3(0.0f, 1.0f, 0.0f); }
static inline CVector3 Up() { return CVector3(0.0f, 0.0f, 1.0f); }

void CCamera::Pitch(float angle) {
    int valid = 0;
    RotateBasis(localToWorld, Right(), -angle);
    worldToClipValid = worldToCameraValid = valid;
}

void CCamera::Roll(float angle) {
    int valid = 0;
    RotateBasis(localToWorld, Front(), -angle);
    worldToClipValid = worldToCameraValid = valid;
}

void CCamera::Yaw(float angle) {
    int valid = 0;
    RotateBasis(localToWorld, Up(), -angle);
    worldToClipValid = worldToCameraValid = valid;
}
#endif
