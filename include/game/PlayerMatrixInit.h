// AI-assisted reconstruction from GR8E69. See docs/research/player-lifecycle.md.
#ifndef GAME_PLAYER_MATRIX_INIT_H
#define GAME_PLAYER_MATRIX_INIT_H
#include "CameraShake.h"

// The inlined matrix constructors share the class check and return the storage.
static inline CMatrix &InitMatrix(CMatrix &matrix) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    return matrix;
}

// Like PlayerFacing.h, retaining the reference returned by the inline constructor.
static inline void RotatePlayerView(CMatrix &matrix, const CVector3 &axis, float angle) {
    CMatrix storage;
    CMatrix &rotation = InitMatrix(storage);
    CVector3 position = matrix.GetPos();
    matrix.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    rotation.BuildRot(axis, angle);
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(rotation, CMatrix::s_TempMat);
    matrix.SetPos(position);
}

#endif
