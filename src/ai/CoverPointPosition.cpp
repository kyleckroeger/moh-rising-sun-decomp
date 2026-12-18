// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBehavior.h"
#include "TriggerObject.h"

void CCoverPoint::GetModifiedPosition(CVector3 &position) const {
    CVector3 offset;
    ((const TriggerObject *)this)->GetPosition(position);
    GetDirectionVector(offset);
    switch (GetStyle()) {
    case 1: {
        offset *= 0.275f;
        position -= offset;
        offset *= 0.25f / 0.275f;
        float x = offset.x;
        offset.x = offset.y;
        offset.y = -x;
        position += offset;
        break;
    }
    case 2: {
        offset *= 0.275f;
        position -= offset;
        offset *= 0.25f / 0.275f;
        float x = offset.x;
        offset.x = -offset.y;
        offset.y = x;
        position += offset;
        break;
    }
    case 3:
        offset *= 1.0f;
        position -= offset;
        break;
    case 4:
    case 5:
        break;
    }
}
