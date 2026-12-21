// AI-assisted reconstruction from GR8E69. See docs/LightVolumes.md and
// docs/research/frontline-mid.md for the CC0 player and scene references.
#ifndef GAME_BASIS_ROTATION_H
#define GAME_BASIS_ROTATION_H
#include "CMatrix.h"

// Preserve the world position while left-multiplying the orientation.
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

static inline void RotatePitch(CMatrix &matrix, float angle) {
    RotateBasis(matrix, CVector3(1.0f, 0.0f, 0.0f), -angle);
}

static inline void RotateRoll(CMatrix &matrix, float angle) {
    RotateBasis(matrix, CVector3(0.0f, 1.0f, 0.0f), -angle);
}

static inline void RotateYaw(CMatrix &matrix, float angle) {
    RotateBasis(matrix, CVector3(0.0f, 0.0f, 1.0f), -angle);
}

#endif
