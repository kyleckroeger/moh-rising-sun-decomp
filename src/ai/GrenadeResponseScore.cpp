// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "GrenadeResponseLists.h"
#include "GrenadeResponse.h"
#include "SceneObjects.h"
#include "Weapon.h"

int CGrenadeResponseBehavior::UpdateHeuristicScore() {
    if (!soldier)
        soldier = ((CAIObjectInterface *)aiObject)->GetSceneNode()->AsSoldierObject();

    float closest = 100000.0f;
    int found = 0;
    int assigned = 0;
    ActiveGrenades::iterator nearIt(0), assignedIt(0), it;
    for (it = g_ActiveGrenades.begin(); it != g_ActiveGrenades.end(); ++it) {
        if ((*it).soldier == soldier) {
            assignedIt = it;
            assigned = 1;
            break;
        }
        if (IsStoppedOnGround(soldier, (*it).grenade) && InDanger(soldier, (*it).grenade)) {
            float d = DistanceSquaredToGrenade(soldier, (*it).grenade);
            if (!found || !(d >= closest)) {
                closest = d;
                found = 1;
                nearIt = it;
            }
        }
    }
    int changed = 0;
    if (!(heuristicScore <= 0.0f) && responseScript) {
        if (finished) {
            heuristicScore = 0.0f;
            changed = 1;
        } else if (responseEvent == 176 && !found) {
            heuristicScore = 0.0f;
            changed = 1;
        }
    } else if (soldier && soldier->GetCurrentWeapon() && soldier->GetCurrentWeapon()->SupportsGrenadeResponseBehavior()) {
        if (assigned) {
            responseEvent = (*assignedIt).event;
            grenade = (*assignedIt).grenade;
            args = &(*assignedIt).args;
            if (!(heuristicScore >= 95.0f))
                changed = 1;
            heuristicScore = 95.0f;
        } else if (found && !(closest >= 144.0f)) {
            responseEvent = 176;
            grenade = (*nearIt).grenade;
            args = &(*nearIt).args;
            if (!(heuristicScore >= 95.0f))
                changed = 1;
            heuristicScore = 95.0f;
        } else if (responseScript) {
            changed = 1;
        }
    }
    return changed;
}
