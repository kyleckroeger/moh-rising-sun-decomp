// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBehavior.h"
#include "TriggerObject.h"
#include "CMatrix.h"

#if defined(DECOMP_COMPARE)
void CCoverPoint::GetDirectionVector(CVector3 &direction) const {
    CMatrix matrix;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    ((const TriggerObject *)this)->GetMatrix(matrix);
    direction = matrix.GetFront();
}
#endif
