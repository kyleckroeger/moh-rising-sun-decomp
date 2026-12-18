// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "GrenadeResponseLists.h"
#include "GrenadeResponse.h"
#include "BSGameObject.h"

extern void *g_pGermanList;
extern "C" float sqrtf(float);

void CGrenadeResponseBehavior::UpdateGrenade(CThrownBullet *bullet) {
    ActiveGrenades::iterator it;
    for (it = g_ActiveGrenades.begin(); it != g_ActiveGrenades.end(); ++it) {
        if ((*it).grenade == bullet)
            break;
    }
    // The caller must have registered the bullet before a response can be assigned.
    CVector3 delta, position;
    BSGO_Basic *best = 0;
    float closest = 0.0f;
    bullet->GetPosition(position);
    if (bullet->beingHandled)
        return;
    for (BSGO_Basic *object = (BSGO_Basic *)g_pGermanList; object; object = object->next) {
        CSoldierObject *candidate = object->GetSceneNode()->AsSoldierObject();
        if (bullet->GetFiredBy() == (ISceneNode *)candidate || !IsAlive(candidate))
            continue;
        delta = GetVectorToGrenade(candidate, bullet);
        float speed = sqrtf(bullet->velocity.LengthSquared());
        if (IsCatchable(candidate, bullet, delta, speed)) {
            bullet->beingHandled = 1;
            best = object;
            (*it).event = 165;
            break;
        }
        if (IsStoppedOnGround(delta, speed) && AIPathFinding::IsPointOnNetwork(position)) {
            float distance = delta.LengthSquaredXY();
            if (!(distance >= 9.0f)) {
                if (!best || !(distance >= closest)) {
                    SetGrenadeHandled(bullet, true);
                    best = object;
                    closest = distance;
                    (*it).event = 174;
                }
            } else if (!(distance >= 36.0f) && (!best || !(distance >= closest))) {
                SetGrenadeHandled(bullet, true);
                best = object;
                closest = distance;
                (*it).event = 175;
            }
        }
    }
    if (best) {
        (*it).soldier = best->GetSceneNode()->AsSoldierObject();
        GrenadeResponseArgs data;
        if (bullet->GetFiredBy())
            data.object = (BSObject *)bullet->GetFiredBy()->GetScriptObject();
        else
            data.object = 0;
        data.grenade = bullet;
        data.nearby = 0;
        CAIObject *ai = best->GetSceneNode()->GetAIObject();
        for (BSGO_Basic *object = (BSGO_Basic *)g_pGermanList; object; object = object->next) {
            CSoldierObject *candidate = object->GetSceneNode()->AsSoldierObject();
            ISceneNode *node = (ISceneNode *)candidate;
            if (bullet->GetFiredBy() != node && object != best &&
                node->GetAIObject()->GetAIStatusVar((aistatus_var)0) > 0 &&
                InDanger(candidate, bullet) && !ai->IsValidTargetTeam(node->GetAIObject()->team))
                data.nearby++;
        }
        (*it).args = data;
    }
}
