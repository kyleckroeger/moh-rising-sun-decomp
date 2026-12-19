// Codex-assisted adaptation from Frontline src/game/anim_obj.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#if defined(DECOMP_COMPARE)
#include "SceneObjects.h"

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

void CAnimObject::Yaw(float angle) {
    RotateZ(transform, angle);
    float heading = yaw + angle;
    float lower = -3.1415927f;
    float upper = 3.1415927f;
    if (!(heading <= upper)) {
        do {
            heading -= 6.2831855f;
        } while (heading > upper);
    }
    if (!(heading >= lower)) {
        do {
            heading += 6.2831855f;
        } while (heading < lower);
    }
    yaw = heading;
}
#endif
