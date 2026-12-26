// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBehavior.h"
#include "TriggerObject.h"

extern "C" float sqrtf(float);
extern float cosCoverPointEffectiveAngle;

static inline void Subtract(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

static inline void Normalize(CVector3 &delta) {
    float length = sqrtf(delta.LengthSquared());
    if (length != 0.0f)
        delta *= 1.0f / length;
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float dot = a.x * b.x;
    dot += a.y * b.y;
    dot += a.z * b.z;
    return dot;
}

int CCoverPoint::ProvidesCover(const CVector3 &point, const CVector3 *target, const CAIObject *actor) const {
    if (point.DistanceSquaredXY(*target) < 25.0f)
        return 0;
    CVector3 direction;
    GetDirectionVector(direction);
    CVector3 delta;
    Subtract(delta, *target, point);
    Normalize(delta);
    if (Dot(delta, direction) < cosCoverPointEffectiveAngle)
        return 0;
    if (!actor)
        return 1;
    {
        float limit = point.DistanceSquaredXY(actor->physics.position);
        for (CAIObject *other = CAIObject::GetGlobalListStart(); other; other = other->nextGlobal) {
            if (other == actor || (other->team && other->team == actor->team))
                continue;
            if (actor->physics.position.DistanceSquared(other->physics.position) < 25.0f)
                return 0;
            float distance = point.DistanceSquaredXY(other->physics.position);
            if (distance < 25.0f || !(distance >= limit))
                return 0;
            Subtract(delta, other->physics.position, point);
            Normalize(delta);
            if (!(Dot(delta, direction) >= 0.0f) && distance < 100.0f)
                return 0;
        }
    }
    return 1;
}
