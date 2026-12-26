// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original AITankObject.cpp; member names are descriptive.
#include "AIBehavior.h"
#include "AIFilterGlobal.h"
#include "AIDoodad.h"

int CAITankObject::ChooseTarget(float) {
    for (CAIObject *other = CAIObject::GetGlobalListStart(); other; other = other->nextGlobal) {
        if (other != this && other->team != team) {
            targeting.SetTarget(other);
            return (int)other->GetSceneNode()->GetScriptObject();
        }
    }
    targeting.SetTarget(0);
    return 0;
}
