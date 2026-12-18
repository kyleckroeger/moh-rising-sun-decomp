// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "SceneObjects.h"
#include "SceneNode.h"
#include "Weapon.h"
#include "AIBehavior.h"
#include "ScriptTimers.h"

int CCoverpointBehavior::UpdateHeuristicScore() {
    CSoldierObject *actor = 0;
    soldier = (CAISoldierObject *)aiObject;
    if (aiObject && ((CAIObjectInterface *)aiObject)->GetSceneNode() &&
        ((CAIObjectInterface *)aiObject)->GetSceneNode()->AsSoldierObject())
        actor = ((CAIObjectInterface *)aiObject)->GetSceneNode()->AsSoldierObject();
    float score;
    if (!actor || !actor->GetCurrentWeapon() || !actor->GetCurrentWeapon()->SupportsCoverpointBehavior()) {
        score = 0.0f;
    } else {
        if (!coverScript) {
            if (ChooseCoverpoint()) {
                // Both paths score 70. Only a forced choice consumes the flag.
                if (forced) {
                    forced = 0;
                    score = 70.0f;
                } else {
                    score = 70.0f;
                }
            } else {
                score = 0.0f;
            }
        } else {
            CheckCoverpointUsefulness();
            if (ended || stopping)
                score = 0.0f;
            else
                score = 70.0f;
        }
    }
    int changed = 0;
    if (heuristicScore != score) {
        heuristicScore = score;
        changed = 1;
    }
    return changed;
}
