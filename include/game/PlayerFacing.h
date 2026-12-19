#ifndef GAME_PLAYER_FACING_H
#define GAME_PLAYER_FACING_H

// Inferred inline rotation, shared by the two player update paths.
#include "CameraShake.h"

static inline void RotatePlayerView(CMatrix &matrix, const CVector3 &axis, float angle) {
    CMatrix rotation;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CVector3 position = matrix.GetPos();
    matrix.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    rotation.BuildRot(axis, angle);
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(rotation, CMatrix::s_TempMat);
    matrix.SetPos(position);
}

static inline void BuildPlayerView(CPlayerObject &player) {
    player.cameraMatrix.BuildTrans(player.cameraOffset);
    if (!player.pathBits.mmgBlocked || player.flags.pitchWhileMounted)
        RotatePlayerView(player.cameraMatrix, CVector3(1.0f, 0.0f, 0.0f), -(player.pitch + player.field_284));
    else
        RotatePlayerView(player.cameraMatrix, CVector3(1.0f, 0.0f, 0.0f), -player.field_284);
}

#endif
