// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic
// reference. Part of the original AISoldierObject.cpp; status-variable meanings and member
// names are descriptive.
#include "AIBehavior.h"
#include "AIFilterGlobal.h"
#include "AIDoodad.h"
#include "ScriptTimers.h"
#include "SceneObjects.h"

void CAISoldierObject::SetSoldierObject(CSoldierObject *soldier) {
    soldierObject = soldier;
    snap.soldierObject = soldier;
}

void CAISoldierObject::PreUpdate() {
    UpdateFromGameObject((IMovingSceneNode *)GetSceneNode());
    CAIObject::PreUpdate();
}

void CAISoldierObject::UpdateFromGameObject(IMovingSceneNode *node) {
    CAIObject::UpdateFromGameObject(node);
    health = *(float *)((char *)filter->bsgo + 20);
}

void CAISoldierObject::Update(float dt) {
    CAIObject::Update(dt);
    targeting.Update();
    CAILocomotion *movement = &locomotion;
    switch (movement->walkType) {
    case 0:
        break;
    case 1:
        splinePath.WalkNextSplinePathPoint();
        break;
    case 2:
        areaPathFinding.WalkAStarPath();
        break;
    case 4:
        cover.WalkToCoverPoint();
        break;
    case 3:
        movement->WalkToArbitraryPoint();
        break;
    }
    UpdateStatus();
    snap.Update(dt);
    movement = &locomotion;
    if (movement->walkType)
        ((CAnimObjectInterface *)soldierObject)->SetMoveTarget(movement->GetCurrentObjectivePosition());
    else if (CheckIncomingFlagAll(2))
        ((CAnimObjectInterface *)soldierObject)->SetMoveTarget(targeting.modifiedPosition);
    if ((statusFlags2 & 1) && !(previousStatusFlags2 & 1))
        BSObjectTriggerEvent(filter->scriptObject, 125, 0, 0, false);
    threatEvaluation.Update(dt);
}

float CAISoldierObject::GetAIValueByName(const char *name) {
    return cover.GetAIValueByName(name);
}

void CAISoldierObject::Init() {
    CAIObject::Init();
    snap.Init();
    SetInitialStatus();
    targetMatchCount = 0;
}

void CAISoldierObject::SetInitialStatus() {
    SetAIStatusVar((aistatus_var)0, (int)(15.0f * (health / maxHealth) + 0.999));
    SetAIStatusVar((aistatus_var)1, unknown599);
    SetAIStatusVar((aistatus_var)2, 4);
    SetAIStatusVar((aistatus_var)3, 1);
    SetAIStatusVar((aistatus_var)4, team);
    SetAIStatusVar((aistatus_var)6, 0);
    SetAIStatusVar((aistatus_var)11, 0);
}

void CAISoldierObject::UpdateStatus() {
    SetAIStatusVar((aistatus_var)0, (int)(15.0f * (health / maxHealth) + 0.999));
    SetAIStatusVar((aistatus_var)2, 4);
    SetAIStatusVar((aistatus_var)3, 1);
}

void CAISoldierObject::SetupTargetMatchList(aistatus_match *list, int count) {
    targetMatchCount = count;
    aistatus_match *out = targetMatchList;
    for (; count > 0; count--)
        *out++ = *list++;
}

float ScoreTarget(CAIObject *object, CAIObject *other) {
    float distance = other->GetDistanceXYZReal(object);
    if (object->IsPlayer() && !(distance >= 10.0f))
        distance *= 0.5f;
    return distance;
}

float ScoreTargetByDistance(const CVector3 &object, const CVector3 &other) {
    float distance = other.Distance(object);
    if (!(distance >= 10.0f))
        distance *= 0.5f;
    return distance;
}
