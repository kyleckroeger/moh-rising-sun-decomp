// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference: the base of the AI
// objects. The global list, high-level states and their behaviors, collision probes, the status values for a target, and
// the field-of-view and line-of-sight checks. Member and helper names are descriptive. See docs/Behaviors.md,
// docs/Targeting.md and docs/research/ai-sight.md.
#include "CRC.h"
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AIAim.h"
#include "AITargeting.h"
#include "ScriptRuntime.h"
#include "AIFilterGlobal.h"
#include "SceneNode.h"
#include "ScriptTimers.h"
#include "AISplinePath.h"
#include "AIMovement.h"
#include "BSGameObject.h"
#include <stdio.h>
#include <string.h>
#include "EnemyTeams.h"

typedef _STL::map<int, _LocationTargetInfo> TargetMap;
extern TargetMap g_registered_targets;
extern int g_iMsgVerbosityLevel;
extern int Gameloop_QueryState();
extern void DebugMsg(const char *, ...);

int g_iAIObjectCount = 0;
static CAIObject *g_paioAIObjectListStart = 0;

// Inline in the original: the compiler put them after the file's other functions. Other files call them, so the definitions
// were here and not in the class.
inline int CAIObject::CheckIncomingFlagAll(unsigned int flags) const { return (statusFlags & flags) == flags; }

inline int CAIObject::GetAIStatusVar(aistatus_var var) const { return status.GetVarValue(var); }

inline void CAIObject::SetAIStatusVar(aistatus_var var, int value) {
    int previous = status.GetVarValue(var);
    status.SetVarValue(var, value);
    if (var == 11 && value == 15 && previous != 15)
        this->OnDeath();
}

inline int CAIObject::IsObjectInFieldOfView(CAIObject &object, float range, float angle) {
    if (object.inShadow)
        range *= object.shadowAmount;
    if (object.IsCrouching())
        range *= 0.75f;
    return IsObjectInFieldOfView(object.physics.position, range, angle, object.IsCrouching(), 0);
}

inline int CAIObject::IsObjectInLineOfSight(const CAITarget &target, float range) {
    bool crouching = false;
    CAIObject *object = target.aiObject;
    if (object) {
        if (object->inShadow)
            range *= object->shadowAmount;
        crouching = object->IsCrouching();
        if (crouching)
            range *= 0.75f;
    }
    return this->IsObjectInLineOfSight(target.GetPosition(), range, crouching, &target);
}

// Whether a team treats the given team as a valid target.
inline int CAIObject::IsValidTargetTeam(unsigned char other) {
    switch (team) {
    case 1:
        switch (other) {
        case 0:
        case 1:
            return 0;
        case 2:
            return 1;
        }
        break;
    case 2:
        switch (other) {
        case 0:
        case 2:
            return 0;
        case 1:
            return 1;
        }
        break;
    case 0:
        switch (other) {
        case 0:
            return 0;
        case 1:
        case 2:
            return 1;
        }
        break;
    }
    return 0;
}

#include "CAIObjectSetup.h"

CAIObjectParameters::CAIObjectParameters() {
    reactionDelay = 0.4f;
    accuracyNear = 0.0872664749622345f;
    trackingDelay = 2.0f;
    accuracyFar = 2.0f;
    hearingRadius = 20.0f;
}

CAIObjectParameters::~CAIObjectParameters() {}

CAIObject::CAIObject(BSObject *script)
    : nextGlobal(0), sceneNode(script->gameObject->GetSceneNode()), scriptObject(script), highLevelState((EAIHighLevelState)0),
      targeting(&physics, &parameters, sceneNode), locomotion(&physics, &targeting, script),
      areaPathFinding(&physics, &locomotion, script), splinePath(&physics, &areaPathFinding, &locomotion, script),
      previousBehavior(0), previousBehaviorScript(0), currentBehavior(0), nextBehavior(0),
      state1Count(0), state2Count(0), state3Count(0), state4Count(0),
      lastUpdateTime(0.0f),
      statusFlags2(0), previousStatusFlags2(0), statusFlags(0), targeterCount(0), field63c(0),
      fieldOfViewListRange(70.0f), fieldOfViewObjectRange(70.0f), fieldOfViewCorpseRange(70.0f),
      fieldOfViewObjectAngle(45.0f), fieldOfViewListAngle(45.0f), fieldOfViewCorpseAngle(45.0f),
      inShadow(0), shadowAmount(1.0f) {
    AI::Log(this, "Created\n");
}

CAIObject::~CAIObject() {
    AI::Log(this, "Destroyed\n");
    targeting.SetTarget(0);
    RemoveFromGlobalList();
    areaPathFinding.CleanupAStarPathWalk();
}

void CAIObject::AddToGlobalList() {
    nextGlobal = g_paioAIObjectListStart;
    g_paioAIObjectListStart = this;
    g_iAIObjectCount++;
}

void CAIObject::RemoveFromGlobalList() {
    CAIObject *previous = 0;
    CAIObject *object = g_paioAIObjectListStart;
    g_iAIObjectCount--;
    for (; object; object = object->nextGlobal) {
        if (object == this)
            break;
        previous = object;
    }
    if (previous)
        previous->nextGlobal = nextGlobal;
    else
        g_paioAIObjectListStart = nextGlobal;
    for (object = g_paioAIObjectListStart; object; object = object->nextGlobal)
        object->RemovePointersTo(this);
}

void CAIObject::RemovePointersTo(CAIObject *object) {
    CAITargeting *targetingModule = &targeting;
    CAITarget current = targetingModule->GetTarget();
    if (current.aiObject == object) {
        if (Gameloop_QueryState() != 5)
            BSObjectTriggerEvent(filter->scriptObject, 65, 0, 0, true);
        targetingModule->SetTarget(0);
    }
    areaPathFinding.RemovePointersTo(object);
    CAITarget *vision = &visionTarget;
    if (visionTarget.aiObject == object)
        vision->Nullify();
    CAITarget *fieldOfViewObject = &fieldOfViewTarget;
    if (fieldOfViewTarget.aiObject == object) {
        if (Gameloop_QueryState() != 5)
            BSObjectTriggerEvent(filter->scriptObject, 65, 0, 0, true);
        fieldOfViewObject->Nullify();
    }
}

CAIObject *CAIObject::GetGlobalListStart() { return g_paioAIObjectListStart; }

void CAIObject::ResetGlobalList() {
    g_paioAIObjectListStart = 0;
    g_iAIObjectCount = 0;
}

void CAIObject::PreUpdate() {}

void CAIObject::Update(float dt) {
    lastUpdateTime = g_aigAIFilterGlobalObject.time;
    UpdateHeuristics((int)dt, false);
    areaPathFinding.Update();
}

void CAIObject::UpdateFromGameObject(IMovingSceneNode *node) {
    sceneNode = node;
    previousStatusFlags2 = statusFlags2;
    statusFlags2 &= 1;
    if (node) {
        CVector3 right, forward, up, position;
        node->GetPosition(position);
        node->GetRightward(right);
        node->GetForward(forward);
        node->GetUpward(up);
        physics.UpdateOrientationFrom(right, forward, up);
        physics.UpdatePositionFrom(position);
    }
}

void CAIObject::Init() { AddToGlobalList(); }

void CAIObject::UpdateHeuristics(int dt, bool force) {
    int count;
    CBehavior **list;
    int changed = 0;
    switch (highLevelState) {
    case 1: count = state1Count; list = state1Behaviors; break;
    case 2: count = state2Count; list = state2Behaviors; break;
    case 3: count = state3Count; list = state3Behaviors; break;
    case 4: count = state4Count; list = state4Behaviors; break;
    default: return;
    }
    for (int i = 0; i < count; i++) {
        CBehavior *behavior = list[i];
        if (behavior->enabled)
            changed = changed || behavior->Update(dt, force);
    }
    if (changed)
        BSObjectTriggerEvent(filter->scriptObject, 268, 0, 0, true);
}

void SendHighLevelStateTransitionEvents(BSObject *object, EAIHighLevelState from, EAIHighLevelState to) {
    int send = 0;
    int event = 0;
    if (from == 1) {
        if (to == 2) { send = 1; event = 424; }
        else if (to == 3) { send = 1; event = 425; }
        else if (to == 4) { send = 1; event = 426; }
    } else if (from == 2) {
        if (to == 1) { send = 1; event = 427; }
        else if (to == 3) { send = 1; event = 428; }
        else if (to == 4) { send = 1; event = 429; }
    } else if (from == 3) {
        if (to == 2) { send = 1; event = 431; }
        else if (to == 4) { send = 1; event = 430; }
    } else if (from == 4) {
        if (to == 3) { send = 1; event = 432; }
    }
    if (send)
        BSObjectTriggerEvent(object, event, 0, 0, true);
}

void CAIObject::SetHighLevelState(EAIHighLevelState state) {
    if (highLevelState != state) {
        SendHighLevelStateTransitionEvents(scriptObject, highLevelState, state);
        EAIHighLevelState previous = highLevelState;
        highLevelState = state;
        this->OnStateChange(previous, state);
        UpdateHeuristics(0, true);
    }
}

int CAIObject::ChooseTarget(float) { return 0; }

// Stand-in. Proven: the original's strings hold these names, in this order, and no surviving function uses them. The four
// high-level states go up in this order. Guessed: the function, its name, and that it was inline.
static inline const char *GetHighLevelStateName(EAIHighLevelState state) {
    const char *name = "other";
    switch (state) {
    case 1: name = "idle"; break;
    case 2: name = "curious"; break;
    case 3: name = "alert"; break;
    case 4: name = "attack"; break;
    }
    return name;
}

static inline void Add(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x + b.x;
    out.y = a.y + b.y;
    out.z = a.z + b.z;
}

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void Offset(CAIObject *ai, CVector3 &point, ECollisionTestDirection direction, float distance) {
    switch ((int)direction) {
    case 0:
        point = ai->physics.axes.axis1;
        point *= distance;
        break;
    case 1: {
        const CVector3 &right = ai->physics.axes.axis0;
        Add(point, ai->physics.axes.axis1, right);
        point *= distance * 0.707f;
        break;
    }
    case 2: {
        const CVector3 &right = ai->physics.axes.axis0;
        point = right;
        point *= distance;
        break;
    }
    case 3: {
        const CVector3 &right = ai->physics.axes.axis0;
        Subtract(point, right, ai->physics.axes.axis1);
        point *= distance * 0.707f;
        break;
    }
    case 4:
        point = ai->physics.axes.axis1;
        point *= -distance;
        break;
    case 5: {
        const CVector3 &right = ai->physics.axes.axis0;
        Add(point, ai->physics.axes.axis1, right);
        point *= -distance * 0.707f;
        break;
    }
    case 6: {
        const CVector3 &right = ai->physics.axes.axis0;
        point = right;
        point *= -distance;
        break;
    }
    case 7: {
        const CVector3 &right = ai->physics.axes.axis0;
        Subtract(point, right, ai->physics.axes.axis1);
        point *= -distance * 0.707f;
        break;
    }
    }
}

float CAIObject::PerformCollisionTest(ECollisionTestDirection direction, float distance, ECollisionTestStyle style) {
    CVector3 point;
    Offset(this, point, direction, distance);
    const CVector3 &origin = physics.position;
    point += origin;
    CVector3 &end = point;
    CVector3 start;
    start = origin;
    if (style == 0 || style == 2 || style == 3) {
        end.z += 1.2f;
        start.z += 1.2f;
        distance = CAIFilterGlobal::GetCollisionDistLineToEnvironment(start, end, filter, distance);
        if (distance != -1.0f)
            return distance;
        end.z -= 1.2f;
        start.z -= 1.2f;
    }
    if ((unsigned int)(style - 1) <= 2) {
        end.z += 0.4f;
        start.z += 0.4f;
        distance = CAIFilterGlobal::GetCollisionDistLineToEnvironment(start, end, filter, distance);
        if (distance != -1.0f)
            return distance;
        end.z -= 0.4f;
        start.z -= 0.4f;
    }
    if (style == 3) {
        start = point;
        end.z += -0.4f;
        start.z += 0.4f;
        if (CAIFilterGlobal::GetCollisionDistLineToEnvironment(start, end, filter, -0.8f) == -1.0f)
            return 0.0f;
    }
    return -1.0f;
}

int CAIObject::IsNearbyPositionOnAStarMesh(ECollisionTestDirection direction, float distance) {
    CVector3 point;
    Offset(this, point, direction, distance);
    const CVector3 &origin = physics.position;
    point += origin;
    return AIPathFinding::IsPointOnNetwork(point);
}

// Stand-in. Proven: the original's constant pool has a 1.0f and then a 0.0f here, and no surviving function uses them, so
// the linker removed one. Its name, body and exact place are unknown.
static void RemovedFunction(float *out) {
    out[0] = 1.0f;
    out[1] = 0.0f;
}

void CAIObject::GetLocation(float *x, float *y, float *z) {
    const CVector3 *location = &physics.position;
    *x = location->x;
    *y = location->y;
    *z = location->z;
}

void CAIObject::GetLocation(CVector3 *out) { GetLocation(&out->x, &out->y, &out->z); }

float CAIObject::GetDistanceXYZReal(CAIObject *other) { return physics.position.Distance(other->physics.position); }

float CAIObject::GetDistanceXYReal(CAIObject *other) { return physics.position.DistanceXY(other->physics.position); }

float CAIObject::GetDistanceSquaredXYReal(CAITarget target) {
    CVector3 location = target.GetPosition();
    return physics.position.DistanceSquaredXY(location);
}

int CAIObject::ComputeStatusDistance(CAITarget *target) {
    CVector3 location = target->GetPosition();
    float distance = physics.position.DistanceXY(location) * 0.1f;
    return !(distance >= 15.0f) ? (int)distance : 15;
}

int CAIObject::ComputeStatusExponentialDistance(CAITarget *target) {
    CVector3 location = target->GetPosition();
    float distance = physics.position.Distance(location);
    if (!(distance >= 64.0f)) {
        if (!(distance >= 16.0f)) {
            if (!(distance >= 4.0f))
                return distance >= 1.0f;
            return !(distance < 9.0f) ? 3 : 2;
        }
        if (!(distance >= 36.0f))
            return !(distance < 25.0f) ? 5 : 4;
        return !(distance < 49.0f) ? 7 : 6;
    }
    if (!(distance >= 144.0f)) {
        if (!(distance >= 100.0f))
            return !(distance < 81.0f) ? 9 : 8;
        return !(distance < 121.0f) ? 11 : 10;
    }
    if (distance < 196.0f) {
        if (distance < 169.0f)
            return 12;
        return 13;
    }
    if (distance < 225.0f)
        return 14;
    return 15;
}

int CAIObject::ComputeStatusThreatValue(CAITarget *target) {
    int threat;
    if (target->aiObject) {
        CAIStatus &status = target->aiObject->status;
        int value = status.GetVarValue((aistatus_var)2);
        int distance = ComputeStatusExponentialDistance(target);
        int count = status.GetVarValue((aistatus_var)6);
        threat = value + (15 - distance) * 2;
        threat /= count + 3;
        if (threat < 0)
            threat = 0;
        else if (threat > 15)
            threat = 15;
    } else {
        threat = 0;
    }
    return threat;
}

int CAIObject::ComputeStatusLOSValue(CAITarget *target) {
    float range = ((AIScriptDataView *)scriptObject->gameObject->GetScriptData())->visionRange;
    bool crouching = false;
    CAIObject *object = target->aiObject;
    if (object) {
        if (object->inShadow)
            range *= object->shadowAmount;
        crouching = object->IsCrouching();
        if (crouching)
            range *= 0.75f;
    }
    if (this->IsObjectInLineOfSight(target->GetPosition(), range, crouching, target))
        return 15;
    return 0;
}

int CAIObject::ComputeStatusIsEnemy(CAITarget *target) {
    CAIObject *object = target->aiObject;
    if (object) {
        if (AreEnemyTeams(team, object->team))
            return 15;
        return 0;
    }
    return 15;
}

CAIObject *CAIObject::GetNextVisionTarget() {
    CAIObject *start = GetGlobalListStart();
    CAIObject *current = visionTarget.aiObject;
    CAIObject *object = start;
    if (current)
        object = current;
    do {
        object = object->nextGlobal;
        if (!object)
            object = start;
        if (object != this && object->status.MatchStatusList(visionMatchList, visionMatchCount)) {
            visionTarget.aiObject = object;
            return object;
        }
    } while (!visionTarget.aiObject ? object != start : object != visionTarget.aiObject);
    return 0;
}

int CAIObject::IsObjectInVisionDistance(const CVector3 &point, float range) const {
    if (!(range > 0.001f)) {
        if (g_iMsgVerbosityLevel > 0)
            printf("Warning: IOIVD - Vision distance is zero, changing to default\n");
        range = 50.0f;
    }
    return physics.position.Distance(point) <= range;
}

void CAIObject::SetupFieldOfViewModeObject(const CAITarget &target, float range, float angle) {
    fieldOfViewTarget = target;
    fieldOfViewObjectRange = range;
    fieldOfViewObjectAngle = angle * 0.0174532942f;
}

void CAIObject::SetupFieldOfViewModeList(aistatus_match *list, int count, float range, float angle) {
    memcpy(visionMatchList, list, count * sizeof(aistatus_match));
    visionMatchCount = count;
    visionTarget.Nullify();
    if (!(range > 0.001f)) {
        if (g_iMsgVerbosityLevel > 0)
            printf("Warning: SFOVML - Vision distance is zero, changing to default\n");
        range = 50.0f;
    }
    fieldOfViewListRange = range;
    if (!(angle > 0.001f))
        angle = 90.0f;
    fieldOfViewListAngle = angle * 0.0174532942f;
}

void CAIObject::SetupFieldOfViewCorpse(float range, float angle) {
    if (!(range > 0.001f)) {
        if (g_iMsgVerbosityLevel > 0)
            printf("Warning: SFOVC - Vision distance is zero, changing to default\n");
        range = 50.0f;
    }
    fieldOfViewCorpseRange = range;
    fieldOfViewCorpseAngle = angle * 0.0174532942f;
}

CAITarget *CAIObject::CheckFieldOfViewModeObject() {
    CAITarget *candidate = &fieldOfViewTarget;
    CAIObject *object = fieldOfViewTarget.aiObject;
    float angle = fieldOfViewObjectAngle;
    float range = fieldOfViewObjectRange;
    if (object->inShadow)
        range *= object->shadowAmount;
    if (object->IsCrouching())
        range *= 0.75f;
    if (IsObjectInFieldOfView(object->physics.position, range, angle, object->IsCrouching(), 0)) {
        CAITargeting *module = &targeting;
        if (candidate->Matches(module->GetTarget())) {
            CVector3 location = candidate->GetPosition();
            module->SetLastSeenTargetPosition(location);
            module->visionVisible = 1;
        }
        return candidate;
    }
    return 0;
}

int CAIObject::CheckFieldOfViewModeList(CAITarget &out) {
    const float crouchScale = 0.75f;
    CAIObject *first = visionTarget.aiObject;
    CAIObject *object;
    for (int i = 0; i <= 0 && (object = GetNextVisionTarget()); i++) {
        float range = fieldOfViewListRange;
        float angle = fieldOfViewListAngle;
        if (object->inShadow)
            range *= object->shadowAmount;
        if (object->IsCrouching())
            range *= crouchScale;
        if (IsObjectInFieldOfView(object->physics.position, range, angle, object->IsCrouching(), 0)) {
            out.SetAsAITarget(object);
            return 1;
        }
        if (object == first)
            break;
    }
    return SearchNonAITargetsInFieldOfView(out);
}

int CAIObject::SearchNonAITargetsInFieldOfView(CAITarget &out) {
    _LocationTargetInfo info;
    BSObject *object = 0;
    info.object = 0;
    CVector3 point;
    TargetMap::iterator it;
    for (it = g_registered_targets.begin(); it != g_registered_targets.end(); it++) {
        info = it->second;
        object = info.object;
        if (!object)
            continue;
        ISceneNode *node = 0;
        WeakPtr<BSGO_Basic, 8> &game = object->gameObject;
        if (game && game->GetSceneNode()) {
            ISceneNode *scene = game->GetSceneNode();
            scene->GetPosition(point);
            node = scene;
        } else if (object->nativeObject) {
            object->nativeObject->GetPosition(point);
        } else {
            continue;
        }
        if (IsObjectInFieldOfView(point, fieldOfViewListRange, fieldOfViewListAngle, false, node)) {
            out.SetAsNonAITarget(object);
            return 1;
        }
    }
    return 0;
}

// Descriptive helper: scale to unit length, leaving a zero vector alone.
static inline void NormalizeVector(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

int CAIObject::CheckFieldOfViewCorpse(CAITarget &out) {
    const float crouchScale = 0.75f;
    for (CAIObject *object = GetGlobalListStart(); object; object = object->nextGlobal) {
        if (object->status.GetVarValue((aistatus_var)11)) {
            float range = fieldOfViewCorpseRange;
            float angle = fieldOfViewCorpseAngle;
            if (object->inShadow)
                range *= object->shadowAmount;
            if (object->IsCrouching())
                range *= crouchScale;
            if (IsObjectInFieldOfView(object->physics.position, range, angle, object->IsCrouching(), 0)) {
                out.SetAsAITarget(object);
                return 1;
            }
        }
    }
    return 0;
}

int CAIObject::IsObjectInFieldOfView(const CVector3 &point, float range, float angle, bool crouching, ISceneNode *ignore) {
    CVector3 direction, eye;
    if (statusFlags & 8)
        return 0;
    this->GetLookDirection(direction, eye);
    NormalizeVector(direction);
    return IsObjectInFieldOfView(eye, direction, point, range, angle, crouching, ignore);
}

int CAIObject::IsObjectInFieldOfView(const CVector3 &eye, const CVector3 &direction, const CVector3 &point, float range, float angle, bool crouching, ISceneNode *ignore) {
    const float one = 1.0f;
    const float x = point.x, y = point.y;
    float z = point.z + 0.8f;
    CVector3 raised(x, y, z);
    CVector3 toPoint = raised;
    toPoint -= eye;
    float length = sqrtf(toPoint.LengthSquared());
    if (length != 0.0f)
        toPoint *= one / length;
    float dot = toPoint.x * direction.x + toPoint.y * direction.y;
    dot += toPoint.z * direction.z;
    float limit = cosf(angle);
    if (IsObjectInVisionDistance(point, range))
        return dot < limit ? 0 : IsObjectOccluded(eye, raised, crouching, ignore);
    return 0;
}

int CAIObject::IsObjectOccluded(const CVector3 &eye, const CVector3 &point, bool crouching, ISceneNode *ignore) {
    float standingHeights[2] = {0.8f, 1.2f};
    float crouchingHeights[2] = {0.8f, 0.1f};
    float *heights = crouching ? crouchingHeights : standingHeights;
    int count = 2;
    for (int i = 0; i < count; i++) {
        CVector3 raised(point.x, point.y, point.z);
        CVector3 &r = raised;
        r.z = point.z + heights[i];
        if (!CAIFilterGlobal::CheckVisionLineToEnvironment(eye, r, sceneNode, ignore))
            return 1;
    }
    return 0;
}

void CAIObject::SetupLineOfSightModeObject(const CAITarget &target, float range) {
    fieldOfViewTarget = target;
    fieldOfViewObjectRange = range;
}

void CAIObject::SetupLineOfSightModeList(aistatus_match *list, int count, float range) {
    memcpy(visionMatchList, list, count * sizeof(aistatus_match));
    visionMatchCount = count;
    visionTarget.Nullify();
    if (!(range > 0.001f)) {
        if (g_iMsgVerbosityLevel > 0)
            printf("Warning: SLOSML - Vision distance is zero, changing to default\n");
        range = 50.0f;
    }
    fieldOfViewListRange = range;
}

CAITarget *CAIObject::CheckLineOfSightModeObject() {
    if (!fieldOfViewTarget.HasTarget())
        return 0;
    CAITargeting *module = &targeting;
    int visible;
    if (fieldOfViewTarget.Matches(module->GetTarget())) {
        visible = IsTargetInLineOfSight(fieldOfViewObjectRange);
        if (visible) {
            CVector3 location = fieldOfViewTarget.GetPosition();
            module->SetLastSeenTargetPosition(location);
            module->visionVisible = 1;
        } else
            module->visionVisible = visible;
    } else
        visible = IsObjectInLineOfSight(fieldOfViewTarget, fieldOfViewObjectRange);
    return visible ? &fieldOfViewTarget : 0;
}

int CAIObject::CheckLineOfSightModeList(CAITarget &out) {
    CAIObject *previous = visionTarget.aiObject;
    for (int i = 0; i <= 0; i++) {
        CAIObject *object = GetNextVisionTarget();
        if (!object)
            return 0;
        CAITarget candidate(object);
        if (IsObjectInLineOfSight(candidate, fieldOfViewListRange)) {
            out.SetAsAITarget(object);
            return 1;
        }
        if (object == previous)
            break;
        previous = object;
    }
    return 0;
}

int CAIObject::IsTargetInLineOfSight(float range) {
    CAITarget current = targeting.GetTarget();
    return this->IsObjectInLineOfSight(current.GetPosition(), range, false, &current);
}

int CAIObject::IsObjectInLineOfSight(const CVector3 &point, float range, bool crouching, const CAITarget *target) {
    CVector3 direction, eye, raised;
    if (statusFlags & 8)
        return 0;
    if (!IsObjectInVisionDistance(point, range))
        return 0;
    this->GetLookDirection(direction, eye);
    float standingHeights[2] = {0.8f, 1.2f};
    float crouchingHeights[2] = {0.8f, 0.1f};
    int count = 2;
    float *heights = crouching ? crouchingHeights : standingHeights;
    BSObject *script = 0;
    if (target) {
        if (!target->nonAI) {
            if (target->aiObject)
                script = target->aiObject->scriptObject;
        } else {
            script = target->scriptObject;
        }
    }
    ISceneNode *ignore = 0;
    if (script && script->gameObject)
        ignore = script->gameObject->GetSceneNode();
    for (int i = 0; i < count; ++i) {
        raised = point;
        if (target && !target->nonAI)
            raised.z += heights[i];
        if (!CAIFilterGlobal::CheckVisionLineToEnvironment(eye, raised, sceneNode, ignore))
            return 1;
    }
    return 0;
}

int CAIObject::IsObjectInLineOfSight(const CVector3 &eye, const CVector3 &point, float range, bool crouching) const {
    CVector3 raised;
    if (statusFlags & 8)
        return 0;
    if (!IsObjectInVisionDistance(point, range))
        return 0;
    float standingHeights[2] = {0.8f, 1.2f};
    float crouchingHeights[2] = {0.8f, 0.1f};
    float *heights = crouching ? crouchingHeights : standingHeights;
    int count = 2;
    for (int i = 0; i < count; ++i) {
        raised = point;
        CVector3 &r = raised;
        r.z += heights[i];
        if (!CAIFilterGlobal::CheckVisionLineToEnvironment(eye, raised, sceneNode, 0))
            return 1;
    }
    return 0;
}

int CAIObject::IsObjectReachable(const CVector3 &point) {
    CVector3 storage, end;
    CVector3 &start = storage;
    const CVector3 &origin = physics.position;
    start = origin;
    start.z += 0.4f;
    end = point;
    end.z += 0.4f;
    return CAIFilterGlobal::CheckCollisionLineToEnvironment(start, end, sceneNode, 0) ^ 1;
}

float CAIObject::GetHearingDistance() { return parameters.hearingRadius; }

float CAIObject::GetAIValueByName(const char *) { return 0.0f; }

CBehavior *CAIObject::FindBestBehavior() {
    int count;
    CBehavior **list;
    switch (highLevelState) {
    case 1: count = state1Count; list = state1Behaviors; break;
    case 2: count = state2Count; list = state2Behaviors; break;
    case 3: count = state3Count; list = state3Behaviors; break;
    case 4: count = state4Count; list = state4Behaviors; break;
    default: return 0;
    }
    float bestValue = 0.0f;
    CBehavior *best = 0;
    for (int i = 0; i < count; i++) {
        if (list[i]->enabled) {
            float value = list[i]->GetCurrentHeuristicScore();
            if (!(value <= bestValue)) {
                best = list[i];
                bestValue = value;
            }
        }
    }
    if (bestValue > 0.01f)
        return best;
    return 0;
}

int CAIObject::ChooseBehavior() {
    CBehavior *best = FindBestBehavior();
    if (best) {
        nextBehavior = best;
        return 1;
    } else {
        previousBehavior = 0;
        nextBehavior = 0;
    }
    return 0;
}

int CAIObject::ChooseNewBehavior() {
    CBehavior *best = FindBestBehavior();
    int chosen;
    if (best == currentBehavior) {
        previousBehavior = 0;
        nextBehavior = 0;
        chosen = 0;
    } else {
        nextBehavior = best;
        chosen = 1;
    }
    return chosen;
}

int CAIObject::StartBehavior() {
    int started = nextBehavior->StartBehavior();
    if (started)
        currentBehavior = nextBehavior;
    nextBehavior = 0;
    return started;
}

void CAIObject::StopBehavior(bool immediate) {
    if (currentBehavior)
        currentBehavior->StopBehavior(immediate);
}

void CAIObject::ClearBehavior() {
    currentBehavior->ReleaseResources();
    previousBehavior = currentBehavior;
    currentBehavior = 0;
}

int CAIObject::GetBehaviorCapability(ECapability capability) {
    int result;
    if (!currentBehavior)
        result = 0;
    else
        result = currentBehavior->GetCapabilities(capability);
    return result;
}

CBehavior *FindMatchingBehaviorFromList(CBehavior **list, int count, EBehaviorType type) {
    CBehavior *found = 0;
    for (int i = 0; i < count; i++) {
        if (list[i]->GetType() == type) {
            found = list[i];
            break;
        }
    }
    return found;
}

int CAIObject::GetPreviousBehaviorType() {
    int result;
    if (!previousBehavior)
        result = 0;
    else
        result = previousBehavior->GetType();
    return result;
}

int CAIObject::GetNextBehaviorType() {
    int result;
    if (!nextBehavior)
        result = 0;
    else
        result = nextBehavior->GetType();
    return result;
}

BSObject *CAIObject::GetNextBehaviorScript() {
    BSObject *result;
    if (!nextBehavior)
        result = 0;
    else
        result = nextBehavior->GetScriptObject();
    return result;
}

CBehavior *FindMatchingBehaviorFromListByCRC(CBehavior **list, int count, int crc) {
    CBehavior *found = 0;
    for (int i = 0; i < count; i++) {
        if (list[i]->GetCRC() == crc) {
            found = list[i];
            break;
        }
    }
    return found;
}

CBehavior *CAIObject::FindMatchingBehviorFromCurrentState(EBehaviorType type) {
    int count;
    CBehavior **list;
    switch (highLevelState) {
    case 1: count = state1Count; list = state1Behaviors; break;
    case 2: count = state2Count; list = state2Behaviors; break;
    case 3: count = state3Count; list = state3Behaviors; break;
    case 4: count = state4Count; list = state4Behaviors; break;
    default: return 0;
    }
    return FindMatchingBehaviorFromList(list, count, type);
}

CBehavior *CAIObject::FindMatchingBehavior(EBehaviorType type) {
    CBehavior *found = FindMatchingBehviorFromCurrentState(type);
    if (found) return found;
    found = FindMatchingBehaviorFromList(state1Behaviors, state1Count, type);
    if (found) return found;
    found = FindMatchingBehaviorFromList(state2Behaviors, state2Count, type);
    if (found) return found;
    found = FindMatchingBehaviorFromList(state3Behaviors, state3Count, type);
    if (found) return found;
    return FindMatchingBehaviorFromList(state4Behaviors, state4Count, type);
}

CBehavior *CAIObject::FindMatchingBehaviorByCRC(int crc) {
    CBehavior *found = FindMatchingBehaviorFromListByCRC(state1Behaviors, state1Count, crc);
    if (found) return found;
    found = FindMatchingBehaviorFromListByCRC(state2Behaviors, state2Count, crc);
    if (found) return found;
    found = FindMatchingBehaviorFromListByCRC(state3Behaviors, state3Count, crc);
    if (found) return found;
    return FindMatchingBehaviorFromListByCRC(state4Behaviors, state4Count, crc);
}

void CAIObject::EnableBehavior(EBehaviorType type) {
    CBehavior *behavior = FindMatchingBehavior(type);
    if (behavior)
        behavior->Enable();
    else {
        char message[120];
        sprintf(message, "AIObject::EnableBehavior - no\tbehavior matches id\t%d\n", type);
        DebugMsg(message);
    }
}

void CAIObject::DisableBehavior(EBehaviorType type) {
    CBehavior *behavior = FindMatchingBehavior(type);
    if (behavior)
        behavior->Disable();
    else {
        char message[120];
        sprintf(message, "AIObject::DisableBehavior - no behavior matches id %d\n", type);
        DebugMsg(message);
    }
}

int CAIObject::IsBehaviorEnabled(EBehaviorType type) {
    CBehavior *behavior = FindMatchingBehavior(type);
    if (behavior)
        return behavior->enabled;
    char message[120];
    sprintf(message, "AIObject::DisableBehavior - no behavior matches id %d\n", type);
    DebugMsg(message);
    return 0;
}

int CAIObject::FindRunAwayPoint(const ISceneNode *source, float distance, CVector3 *out, bool option) {
    if (!g_scene.IsNodeInScene(source))
        return 0;
    CVector3 point;
    if (source)
        source->GetPosition(point);
    if (!(physics.position.Distance(point) + 0.01f < distance))
        return 0;
    CAreaPathNode *node = areaPathFinding.GreedySearchAwayFromPoint(point, distance, option);
    if (node) {
        node->GetFurthestVertex(physics.position, point, out, option);
        node->BiasTowardCentroid(out, 0.01f);
        return 1;
    }
    return 0;
}

#include "CAIStatusInline.h"
