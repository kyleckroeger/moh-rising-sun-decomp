// AI-assisted partial reconstruction from GR8E69. See docs/LightVolumes.md.
#if defined(DECOMP_COMPARE)
#include "Light.h"

static inline CMatrix *InitMatrix(CMatrix *m) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    return m;
}

static inline CVector3 Unit(float x, float y, float z) {
    return CVector3(x, y, z);
}

static inline void RotateBasis(CMatrix &matrix, const CVector3 &axis, float angle) {
    CMatrix storage;
    CMatrix &rotation = *InitMatrix(&storage);
    CVector3 saved = matrix.GetPos();
    matrix.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    rotation.BuildRot(axis, angle);
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(rotation, CMatrix::s_TempMat);
    matrix.SetPos(saved);
}

void CLight::Pitch(float angle) {
    RotateBasis(localToWorld, Unit(1.0f, 0.0f, 0.0f), -angle);
}

void CLight::Roll(float angle) {
    RotateBasis(localToWorld, Unit(0.0f, 1.0f, 0.0f), -angle);
}

void CLight::Yaw(float angle) {
    RotateBasis(localToWorld, Unit(0.0f, 0.0f, 1.0f), -angle);
}
#endif
