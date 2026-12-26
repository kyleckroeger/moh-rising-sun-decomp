// AI-assisted reconstruction from GR8E69. See docs/research/mounted-ai.md.
#include "profile.h"
#include "AIBehavior.h"
#include "TriggerObject.h"
#include "CMatrix.h"
#include <map>

struct MMGBidInfo;
typedef _STL::map<TriggerObject *, MMGBidInfo *> BidInfoMap;
extern BidInfoMap g_MMGBidInfoMap;
bool CanClaimMMG(TriggerObject *, CAIObject *);
extern "C" float sqrtf(float);

static inline void Normalize(CVector3 &vector) {
    float length = sqrtf(vector.LengthSquared());
    if (length != 0.0f)
        vector *= 1.0f / length;
}

static inline void Direction(CVector3 &direction, const CVector3 &to, const CVector3 &from) {
    direction.x = to.x - from.x;
    direction.y = to.y - from.y;
    direction.z = to.z - from.z;
    Normalize(direction);
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float dot = a.x * b.x + a.y * b.y;
    dot += a.z * b.z;
    return dot;
}

static inline float GunDistance(CAIObject *object, const CVector3 &position) {
    return object->physics.position.Distance(position);
}

TriggerObject *CMountedMachineGunBehavior::ChooseMMGPoint() {
    BidInfoMap::iterator it(0);
    CAITarget target = aiObject->targeting.GetTarget();
    TriggerObject *chosen = 0;
    float closest = 25.0f;
    for (it = g_MMGBidInfoMap.begin(); it != g_MMGBidInfoMap.end(); it++) {
        TriggerObject *trigger = (*it).first;
        CVector3 position;
        trigger->GetPosition(position);
        if (!forced) {
            if (!CanClaimMMG(trigger, aiObject))
                continue;
            if (!((CAISoldierObject *)aiObject)->activityZone.IsPointUsable(position))
                continue;
            if (aiObject->IsValidTargetTeam(trigger->GetInt("Team")))
                continue;
            CVector3 forward;
            {
                CMatrix storage;
                CMatrix &matrix = storage;
                if (!CMatrix::s_ClassInit)
                    CMatrix::InitClass();
                trigger->GetMatrix(matrix);
                forward = storage.GetFront();
            }
            Normalize(forward);
            if (target.HasTarget()) {
                CVector3 direction;
                Direction(direction, target.GetPosition(), position);
                if (Dot(direction, forward) < 0.866f)
                    continue;
            }
            int blocked = 0;
            for (CAIObject *other = CAIObject::GetGlobalListStart(); other; other = other->nextGlobal) {
                if (other == aiObject || (other->team && other->team == aiObject->team))
                    continue;
                if (position.Distance(other->physics.position) < 5.0f) {
                    blocked = 1;
                    break;
                }
            }
            if (blocked)
                continue;
        }
        float distance = GunDistance(aiObject, position);
        if (!(distance <= 2.0f) && !AIPathFinding::IsPointOnNetwork(position))
            continue;
        if (!(distance >= closest)) {
            chosen = trigger;
            closest = distance;
        }
    }
    return chosen;
}
