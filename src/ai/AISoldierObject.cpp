// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference: the AI of a
// soldier. See docs/Behaviors.md and docs/research/ai-sight.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AITargeting.h"
#include "AIBehavior.h"
#include "AIFilterGlobal.h"
#include "AIDoodad.h"
#include "ScriptTimers.h"
#include "SceneObjects.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"

void *CAISoldierObject::operator new(unsigned int, void *place) { return place; }

void CAISoldierObject::operator delete(void *) {}

CAISoldierObject::CAISoldierObject(void *owner)
    : CAIObject(((CAIFilterObject *)owner)->scriptObject), targetMatchCount(0),
      tactics(&physics, &targeting, this), threatEvaluation(this, &physics, scriptObject),
      follow(&activityZone) {
    filter = (CAIFilterObject *)owner;
    soldierObject = 0;
    snap.SetPhysics(&physics);

    mountedGun.aiObject = this;
    lead.aiObject = this;
    follow.aiObject = this;
    scripted.aiObject = this;
    grenade.aiObject = this;
    polemine.aiObject = this;

    state1Behaviors[0] = &lead;
    state1Behaviors[1] = &follow;
    state1Behaviors[2] = &scripted;
    state1Behaviors[3] = &grenade;
    state1Behaviors[4] = &polemine;
    state1Count = 4;

    state2Behaviors[0] = &lead;
    state2Behaviors[1] = &follow;
    state2Behaviors[2] = &scripted;
    state2Behaviors[3] = &grenade;
    state2Behaviors[4] = &polemine;
    state2Count = 5;

    state3Behaviors[0] = &mountedGun;
    state3Behaviors[1] = &lead;
    state3Behaviors[2] = &follow;
    state3Behaviors[3] = &scripted;
    state3Behaviors[4] = &cover;
    state3Behaviors[5] = &grenade;
    state3Behaviors[6] = &polemine;
    state3Count = 7;

    sword.aiObject = this;
    pistol.aiObject = this;
    rifle.aiObject = this;
    cover.aiObject = this;
    unarmed.aiObject = this;

    state4Behaviors[0] = &mountedGun;
    state4Behaviors[1] = &sword;
    state4Behaviors[2] = &scripted;
    state4Behaviors[3] = &pistol;
    state4Behaviors[4] = &rifle;
    state4Behaviors[5] = &cover;
    state4Behaviors[6] = &grenade;
    state4Behaviors[7] = &unarmed;
    state4Behaviors[8] = &follow;
    state4Behaviors[9] = &polemine;
    state4Count = 10;
}

CAISoldierObject::~CAISoldierObject() {
    if (currentBehavior) {
        currentBehavior->StopBehavior(true);
        currentBehavior->ReleaseResources();
        currentBehavior = 0;
    }
}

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
        ((CAnimObject *)soldierObject)->SetMoveTarget(movement->GetCurrentObjectivePosition());
    else if (CheckIncomingFlagAll(2))
        ((CAnimObject *)soldierObject)->SetMoveTarget(targeting.modifiedPosition);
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

typedef _STL::map<int, _LocationTargetInfo> TargetMap;
extern TargetMap g_registered_targets;
float ScoreTarget(CAIObject *, CAIObject *);
float ScoreTargetByDistance(const CVector3 &, const CVector3 &);

static inline void ScoreCurrentTarget(CAIObject *self, CAIObject *&best, float &score, bool keep) {
    if (keep) {
        best = self->targeting.GetTarget().aiObject;
        score = ScoreTarget(best, self) - 2.0f;
    }
}

int CAISoldierObject::ChooseTarget(float range) {
    CAIObject *start = CAIObject::GetGlobalListStart();
    float score = 0.0f;
    CAIObject *best = 0;
    _LocationTargetInfo selection;
    selection.object = 0;
    CVector3 point, eye;
    ScoreCurrentTarget(this, best, score,
        targeting.GetTarget().aiObject &&
        targeting.GetTarget().aiObject->GetAIStatusVar((aistatus_var)0) > 0 &&
        targeting.GetTarget().aiObject->GetAIStatusVar((aistatus_var)11) != 15);

    for (CAIObject *other = start; other; other = other->nextGlobal) {
        if (other == this || other == best || !IsValidTargetTeam(other->team))
            continue;
        if (other->GetAIStatusVar((aistatus_var)0) <= 0 || other->GetAIStatusVar((aistatus_var)11) == 15)
            continue;
        float candidate = ScoreTarget(other, this);
        if ((!best || !(candidate >= score)) && CAIObject::IsObjectInLineOfSight(CAITarget(other), range)) {
            score = candidate;
            best = other;
        }
    }
    if (targeting.IsNonAITarget()) {
        // IsNonAITarget has already checked the script pointer.
        BSObject *object = targeting.GetTarget().scriptObject;
        selection.object = object;
        GetLocation(&eye);
        if (object && object->gameObject && object->gameObject->GetSceneNode())
            object->gameObject->GetSceneNode()->GetPosition(point);
        else if (object->nativeObject)
            object->nativeObject->GetPosition(point);
        score = ScoreTargetByDistance(eye, point) - 2.0f;
    } else {
        score = 50000.0f;
    }

    // Each successful visit replaces the previous choice. The cutoff above
    // stays fixed throughout this scan.
    TargetMap::iterator it;
    CAITarget target;
    for (it = g_registered_targets.begin(); it != g_registered_targets.end(); it++) {
        _LocationTargetInfo info = it->second;
        if (!info.object)
            continue;
        if (info.object->gameObject && info.object->gameObject->GetSceneNode())
            info.object->gameObject->GetSceneNode()->GetPosition(point);
        else if (info.object && info.object->nativeObject)
            info.object->nativeObject->GetPosition(point);
        else
            continue;
        if (IsValidTargetTeam(info.team)) {
            target.SetAsNonAITarget(info.object);
            GetLocation(&eye);
            if (!(ScoreTargetByDistance(point, eye) >= score) && (!best || !info.enabled) &&
                IsObjectInLineOfSight(point, range, false, &target))
                selection = it->second;
        }
    }
    if (selection.object) {
        targeting.SetNonAITarget(selection.object);
        return (int)selection.object;
    }
    if (best) {
        targeting.SetTarget(best);
        if (best->GetSceneNode())
            return (int)best->GetSceneNode()->GetScriptObject();
    }
    targeting.SetTarget(0);
    return 0;
}

ISceneNode *CAISoldierObject::GetSceneNode() { return (ISceneNode *)soldierObject; }

void CAISoldierObject::OverrideLOSPosition(const CVector3 &position) {
    losOverride = 1;
    losOverridePosition = position;
}

void CAISoldierObject::StopOverrideLOSPosition() { losOverride = 0; }

int CAISoldierObject::IsObjectInLineOfSight(const CVector3 &point, float range, bool crouching, const CAITarget *target) {
    if (losOverride && CAIObject::IsObjectInLineOfSight(losOverridePosition, point, range, crouching))
        return 1;
    return CAIObject::IsObjectInLineOfSight(point, range, crouching, target);
}

void CAISoldierObject::GetLookDirection(CVector3 &forward, CVector3 &position) {
    CMatrix matrix;
    soldierObject->GetLookMatrix(matrix);
    forward = matrix.GetFront();
    position = matrix.GetPos();
}

void CAISoldierObject::OnStateChange(EAIHighLevelState previous, EAIHighLevelState next) {
    threatEvaluation.OnStateChange(previous, next);
}

void CAISoldierObject::OnDeath() {
    for (CAIObject *other = CAIObject::GetGlobalListStart(); other; other = other->nextGlobal) {
        CAISoldierObject *soldier = other->AsAISoldierObject();
        if (soldier)
            soldier->threatEvaluation.AIDied(scriptObject);
    }
}

CAISoldierObject *CAISoldierObject::AsAISoldierObject() { return this; }

// Two stand-ins. Proven: the original's constant pool ends with two more 1.0f, and no surviving function uses them. A function
// never repeats a constant, so the linker removed two. Their names and bodies are unknown.
static float RemovedFunction1() { return 1.0f; }
static float RemovedFunction2() { return 1.0f; }
