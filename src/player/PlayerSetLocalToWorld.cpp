// Codex-assisted adaptation from Frontline src/game/player.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "CameraShake.h"

static inline void PitchCamera(CMatrix &matrix, float angle) {
    float rotationAngle = -angle;
    CVector3 right(1.0f, 0.0f, 0.0f);
    CVector3 *axis = &right;
    CMatrix rotation;
    CMatrix *turn = &rotation;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    CVector3 position(matrix.GetPos());
    matrix.SetPos(CVector3(0.0f, 0.0f, 0.0f));
    turn->BuildRot(*axis, rotationAngle);
    CMatrix::s_TempMat = matrix;
    matrix.Multiply(*turn, CMatrix::s_TempMat);
    matrix.SetPos(position);
}

void CPlayerObject::SetTMLocalToWorld(const CMatrix &matrix) {
    localToWorld = matrix;
    float roll;
    matrix.ToEulerXYZ(pitch, roll, yaw);
    cameraMatrix.BuildTrans(cameraOffset);
    if (!(pathFlags & 0x200) || flags.pitchWhileMounted)
        PitchCamera(cameraMatrix, pitch);
    position = localToWorld.GetPos();
}
