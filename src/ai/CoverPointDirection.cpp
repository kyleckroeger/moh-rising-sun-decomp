// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBehavior.h"
#include "TriggerObject.h"
#include "CMatrix.h"

// Descriptive helper for the guarded class setup at a local matrix's construction.
static inline CMatrix &InitMatrix(CMatrix &matrix) {
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    return matrix;
}

void CCoverPoint::GetDirectionVector(CVector3 &direction) const {
    CMatrix matrix;
    CMatrix &local = InitMatrix(matrix);
    ((const TriggerObject *)this)->GetMatrix(local);
    direction = CVector3(matrix.row[1].x, matrix.row[1].y, matrix.row[1].z);
}
