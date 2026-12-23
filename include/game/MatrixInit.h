#ifndef GAME_MATRIX_INIT_H
#define GAME_MATRIX_INIT_H
// AI-assisted reconstruction from GR8E69. See docs/Matrix.md.
#include "CMatrix.h"

// CMatrix's default constructor, written as a helper until the class gets one.
// Frontline keeps a weak __defctor__7CMatrixFv, so the constructor takes a
// defaulted argument there; matched code asks for the identity with it. Rising
// Sun code shows the same argument as an extra zero that later stores share.
static inline CMatrix &InitMatrix(CMatrix &matrix, int identity = 0) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    if (identity)
        matrix.GetSlot(0);
    return matrix;
}

#endif
