// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "profile.h"
#include "AIBehavior.h"
#include "TriggerObject.h"
#include "SceneNode.h"
#include <list>

#if defined(DECOMP_COMPARE)
typedef _STL::list<CCoverPoint *> CoverPointList;
extern CoverPointList g_Coverpoints;

extern "C" float sqrtf(float);

static inline void Direction(CVector3 &delta, const CVector3 &to, const CVector3 &origin) {
    delta.x = to.x - origin.x;
    delta.y = to.y - origin.y;
    delta.z = to.z - origin.z;
    float length = sqrtf(delta.LengthSquared());
    if (length != 0.0f)
        delta *= 1.0f / length;
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

CCoverPoint *ChooseCoverPointByType(const CVector3 &origin, const CVector3 *target,
                                   ECoverPointSelectionType type, float limit,
                                   float range, CAIObject *actor) {
    float best = 0.0f;
    CVector3 point, direction, approach;
    unsigned char team = actor ? actor->team : 0;
    float separation = target->DistanceSquared(origin);
    if (!(separation >= 25.0f))
        return 0;
    Direction(direction, *target, origin);
    best = limit;
    CCoverPoint *chosen = 0;
    CoverPointList::iterator it;
    for (it = g_Coverpoints.begin(); it != g_Coverpoints.end(); ++it) {
        CCoverPoint *cover = *it;
        unsigned char side = cover->Team();
        if (!cover->IsAvailable() || (side && side != team))
            continue;
        cover->GetModifiedPosition(point);
        if (!((CAISoldierObject *)actor)->activityZone.IsPointUsable(point))
            continue;
        float toTarget = target->DistanceSquared(point);
        if (toTarget >= range)
            continue;
        float distance = origin.DistanceSquared(point);
        if (distance >= best || distance >= toTarget || cover->IsBlocked(point))
            continue;
        Direction(approach, point, origin);
        float dot = Dot(direction, approach);
        int match;
        switch (type) {
        // The first case repeats the distance test with the operands reversed.
        case CoverSelection0:
            match = !(dot <= 0.38f) && !(toTarget >= distance) && distance < separation;
            break;
        case CoverSelection1:
            match = !(dot <= 0.38f) && !(distance >= toTarget) && distance < separation;
            break;
        case CoverSelection2:
            match = !(__builtin_fabsf(dot) >= 0.38f) && !(distance >= toTarget) && separation < distance;
            break;
        case CoverSelection3:
            match = !(__builtin_fabsf(dot) >= 0.38f) && !(distance >= toTarget) && distance < separation;
            break;
        case CoverSelection4:
            match = !(dot >= -0.38f) && !(distance >= toTarget) && separation < distance;
            break;
        case CoverSelection5:
            match = !(dot >= -0.38f) && !(distance >= toTarget) && distance < separation;
            break;
        case CoverSelection6:
            match = 1;
            break;
        default:
            match = 0;
            break;
        }
        if (match) {
            int usable = target ? cover->ProvidesCover(point, target, actor) : 1;
            if (usable) {
                best = distance;
                chosen = cover;
            }
        }
    }
    return chosen;
}
#endif
