// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference: the AI of a tank.
// ChooseTarget is adapted from Frontline's src/game/AITankObject.cpp (CC0). Status-variable meanings
// and member names are descriptive. See docs/Behaviors.md and docs/research/frontline-mid.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AITargeting.h"
#include "AIBehavior.h"
#include "AIFilterGlobal.h"
#include "AIDoodad.h"
#include "SceneObjects.h"

CAITankObject::CAITankObject(void *owner) : CAIObject(((CAIFilterObject *)owner)->scriptObject) {
    filter = (CAIFilterObject *)owner;
    targetMatchCount = 0;
}

CAITankObject::~CAITankObject() {}

void *CAITankObject::operator new(unsigned int, void *place) { return place; }

void CAITankObject::operator delete(void *) {}

void CAITankObject::UpdateFromGameObject(IMovingSceneNode *node) {
    CAIObject::UpdateFromGameObject(node);
    health = *(float *)((char *)filter->bsgo + 20);
}

void CAITankObject::PreUpdate() {
    UpdateFromGameObject((IMovingSceneNode *)GetSceneNode());
    CAIObject::PreUpdate();
}

// HierObjectGetAimAngle reads the same two tank vectors.
struct TankAimView {
    char unknown[3024];
    CVector3 standard;
    CVector3 alternate;
};

static inline bool ShouldAim(CAIObject *ai) {
    if (!ai->targeting.GetTarget().aiObject)
        return false;
    if (!ai->CheckIncomingFlagAll(2))
        return false;
    return true;
}

void CAITankObject::Update(float dt) {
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
    case 3:
        movement->WalkToArbitraryPoint();
        break;
    }
    UpdateStatus();
    if (ShouldAim(this)) {
        ((TankAimView *)tankNode)->standard = targeting.targetMotion.value;
        ((TankAimView *)tankNode)->alternate = targeting.modifiedPosition;
    }
}

void CAITankObject::Init() {
    CAIObject::Init();
    SetInitialStatus();
    targetMatchCount = 0;
}

void CAITankObject::SetInitialStatus() {
    SetAIStatusVar((aistatus_var)0, (int)(health / maxHealth * 15.0f + 0.999));
    SetAIStatusVar((aistatus_var)1, unknown599);
    SetAIStatusVar((aistatus_var)2, 4);
    SetAIStatusVar((aistatus_var)3, 1);
    SetAIStatusVar((aistatus_var)4, team);
    SetAIStatusVar((aistatus_var)6, 0);
}

void CAITankObject::UpdateStatus() {
    SetAIStatusVar((aistatus_var)0, (int)(health / maxHealth * 15.0f + 0.999));
    SetAIStatusVar((aistatus_var)2, 4);
    SetAIStatusVar((aistatus_var)3, 1);
}

void CAITankObject::SetupTargetMatchList(aistatus_match *list, int count) {
    aistatus_match *out = targetMatchList;
    for (; count > 0; count--)
        *out++ = *list++;
}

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

ISceneNode *CAITankObject::GetSceneNode() { return tankNode; }

void CAITankObject::GetLookDirection(CVector3 &forward, CVector3 &position) {
    CMatrix matrix;
    ((CTankObject *)tankNode)->GetLookMatrix(matrix);
    forward = matrix.GetFront();
    position = matrix.GetPos();
}

CAITankObject *CAITankObject::FindTank() {
    for (CAIObject *object = CAIObject::GetGlobalListStart(); object; object = object->nextGlobal) {
        if (object->AsAITankObject())
            return object->AsAITankObject();
    }
    return 0;
}

CAITankObject *CAITankObject::AsAITankObject() { return this; }
