// Codex-assisted adaptation from Frontline src/game/player.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#if defined(DECOMP_COMPARE)
#include "CameraShake.h"

static inline void Turn(CMatrix &matrix, const CVector3 &axis, float rotationAngle) {
    CMatrix rotation;
    CMatrix *turn = &rotation;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CVector3 position(matrix.GetPos());
    matrix.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    turn->BuildRot(axis, rotationAngle);
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(*turn, CMatrix::s_TempMat);
    matrix.SetPos(position);
}

static inline void RotateZ(CMatrix &matrix, float angle) {
    CVector3 axis(0.0f, 0.0f, 1.0f);
    Turn(matrix, axis, -angle);
}

void CPlayerObject::Yaw(float angle) {
    RotateZ(localToWorld, angle);
    yaw += angle;
}
#endif
