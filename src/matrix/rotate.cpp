// AI-assisted reconstruction from GR8E69. See docs/Matrix.md.
#include "game/CMatrix.h"

void CMatrix::Rotate(const CVector3 &axis, float angle) {
    CMatrix storage;
    CMatrix &rotation = storage;
    if (!s_ClassInit)
        InitClass();
    rotation.BuildRot(axis, angle);
    s_TempMat = *this;
    Multiply(s_TempMat, rotation);
}
