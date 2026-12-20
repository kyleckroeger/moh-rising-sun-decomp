// AI-assisted reconstruction from GR8E69. See docs/research/ai-sight.md.
#include "AIBehavior.h"
#include "SceneObjects.h"

int CAISoldierObject::IsObjectInLineOfSight(const CVector3 &point, float range, bool crouching, const CAITarget *target) {
    CAIObject *self = (CAIObject *)this;
    if (losOverride && self->IsObjectInLineOfSight(losOverridePosition, point, range, crouching))
        return 1;
    return self->IsObjectInLineOfSight(point, range, crouching, target);
}

void CAISoldierObject::GetLookDirection(CVector3 &forward, CVector3 &position) {
    CMatrix storage;
    CMatrix &matrix = storage;
    if (!CMatrix::s_ClassInit)
        CMatrix::InitClass();
    soldierObject->GetLookMatrix(matrix);
    forward = matrix.GetFront();
    position = matrix.GetPos();
}
