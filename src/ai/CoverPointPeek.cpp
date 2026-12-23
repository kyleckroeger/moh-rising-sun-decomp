// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBehavior.h"
#include "TriggerObject.h"

// Inferred setter: the original stores this z through the vector's saved address.
static inline void SetZ(CVector3 &v, float z) { v.z = z; }

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

CVector3 CCoverPoint::GetPeekLocation() {
    CVector3 offset, result;
    GetDirectionVector(offset);
    int style = GetStyle();
    if (style == 1) {
        float x = offset.x;
        offset.x = -offset.y;
        offset.y = x;
    } else if (style == 2) {
        float x = offset.x;
        offset.x = offset.y;
        offset.y = -x;
    } else if (style == 3 || style == 4 || style == 5) {
        offset.x = 0.0f;
        offset.y = 0.0f;
        SetZ(offset, 1.0f);
    }
    offset *= 0.8f;
    CVector3 point;
    GetModifiedPosition(point);
    Add(result, point, offset);
    result.z += 1.0f;
    return result;
}
