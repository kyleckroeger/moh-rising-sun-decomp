// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference: what an AI object aims
// at. The current target and where it was last seen, the lagged and randomly offset aim point, how each weapon adjusts
// it, grenade throws, and the script-registered location targets. Member and helper names are inferred. See
// docs/Targeting.md and docs/research/ai-sight.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AITargeting.h"
#include "AIFilterGlobal.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "LocationTargetInfo.h"
#include "ScriptTimers.h"
#include "MathFun.h"

long long MathFunGetRandomPercent();
int MathFunTestPercent(long long, long long);
float MathFunRandomRealSigned(float, float);

CAITargeting::CAITargeting(CAIPhysics *physics, CAIObjectParameters *parameters, ISceneNode *sceneNode)
    : physics(physics), parameters(parameters), sceneNode(sceneNode), lastSeenTime(0.0f), lastSeenSet(0),
      visionVisible(0), aimDirty(0), alerted(0), targetUpdateTime(0.0f), weapon(0), aimMode(WeaponAimModeUnset),
      inverseBulletSpeed(1.0f) {}

void CAITargeting::GetLastSeenTargetPosition(CVector3 &out) {
    out = lastSeenPosition;
}

void CAITargeting::GetModifiedTargetPosition(CVector3 &out) {
    out = modifiedPosition;
}

void CAITargeting::SetLastSeenTargetPosition(const CVector3 &position) {
    lastSeenPosition = position;
    lastSeenSet = 1;
}
int CAITargeting::IsLastSeenTargetPositionSet() {
    return lastSeenSet;
}
int CAITargeting::CouldVisionSeeTarget() {
    return visionVisible;
}

void CAITargeting::Update() {
    if (UpdateReactionTime()) {
        if (GetTarget().aiObject)
            UpdateTargetPosition();
        else if (GetTarget().scriptObject)
            UpdateNonAITargetPosition();
    }
}

bool CAITargeting::UpdateReactionTime() {
    if (!target.HasTarget()) {
        if (!(lastSeenTime + 3.0f <= g_aigAIFilterGlobalObject.time))
            lastSeenSet = 0;
    } else if (lastSeenSet) {
        lastSeenTime = g_aigAIFilterGlobalObject.time;
    }
    return true;
}

static inline void Scale(CVector3 &out, const CVector3 &v, float t) {
    out.x = v.x * t;
    out.y = v.y * t;
    out.z = v.z * t;
}

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}

void CAITargeting::UpdateTargetPosition() {
    CAIObject *other = target.aiObject;
    CVector3 point;
    if (visionVisible)
        point = other->physics.position;
    else
        GetLastSeenTargetPosition(point);
    CVector3 zero;
    zero.Zero();
    CVector3 motion;
    float dt = g_aigAIFilterGlobalObject.time - targetUpdateTime;
    motion = other->physics.displacement;
    motion -= physics->displacement;
    relativeMotion.Update(motion, zero, dt);
    targetMotion.Update(point, motion, dt);

    const CVector3 &pos = point;
    float distance = physics->position.Distance(pos);
    if (aimDirty && CouldVisionSeeTarget()) {
        CVector3 offset;
        Scale(offset, relativeMotion.value, parameters->accuracyFar * 0.1f);
        CVector3 forward;
        Subtract(forward, point, physics->position);
        float length = sqrtf(forward.LengthSquared());
        if (length != 0.0f)
            forward *= 1.0f / length;
        forward *= Dot(forward, offset);
        offset -= forward;
        offset += positionOffsetMin;
        aimOffset.Update(offset, zero, dt);
    }
    if (alerted) {
        UpdatePostionOffsetMin();
        alerted = 0;
        aimDirty = 0;
    }
    modifiedPosition = targetMotion.value;
    AdjustAimPosition(&modifiedPosition, weapon, &aimMode);
    CVector3 shift;
    Scale(shift, aimOffset.value, distance);
    modifiedPosition += shift;
    targetUpdateTime = g_aigAIFilterGlobalObject.time;
}

void CAITargeting::UpdateNonAITargetPosition() {
    if (target.scriptObject) {
        WeakPtr<BSGO_Basic, 8> &gameObject = target.scriptObject->gameObject;
        if (gameObject && gameObject->GetSceneNode()) {
            gameObject->GetSceneNode()->GetPosition(targetMotion.value);
            modifiedPosition = targetMotion.value;
            lastSeenPosition = targetMotion.value;
            lastSeenSet = 1;
            AdjustAimPosition(&modifiedPosition, weapon, &aimMode);
            targetUpdateTime = g_aigAIFilterGlobalObject.time;
        }
    }
}

void CAITargeting::CalculateTargetPosition() {
    aimMode = WeaponAimModeUnset;
    CAIObject *other = target.aiObject;
    CVector3 zero;
    zero.Zero();
    const float logTen = 2.302585f;
    const float twoPi = 6.2831855f;
    float decay = logTen / (parameters->accuracyFar * (parameters->trackingDelay * 3.0f));
    float frequency = twoPi / parameters->trackingDelay;
    float rate = frequency * frequency + decay * decay;
    float lag = decay * 2.0f;
    relativeMotion.Init(rate, lag);
    CVector3 motion;
    if (other) {
        motion = other->physics.displacement;
        relativeMotion.Reset(other->physics.displacement, zero);
    } else {
        motion.Zero();
        relativeMotion.Reset(motion, zero);
    }
    motion -= physics->displacement;

    CVector3 offset;
    offset.x = MathFunRandomRealSigned(parameters->accuracyFar, parameters->accuracyFar * 2.0f);
    offset.y = MathFunRandomRealSigned(parameters->accuracyFar, parameters->accuracyFar * 2.0f);
    offset.z = MathFunRandomRealSigned(parameters->accuracyFar, parameters->accuracyFar * 2.0f);
    offset *= 0.05f;
    const CVector3 &initial = offset;
    UpdatePostionOffsetMin();
    aimOffset.Init(rate, lag);
    aimOffset.Reset(initial, zero);

    decay = logTen / parameters->trackingDelay;
    targetMotion.Init(frequency * frequency + decay * decay, decay * 2.0f);
    targetMotion.Reset(target.GetPosition(), zero);
    float distance = physics->position.Distance(targetMotion.value);
    modifiedPosition = targetMotion.value;
    AdjustAimPosition(&modifiedPosition, weapon, &aimMode);
    Scale(offset, aimOffset.value, distance);
    modifiedPosition += offset;
    targetUpdateTime = g_aigAIFilterGlobalObject.time;
}

// The aim error range in the parameter block; the name is inferred.
static inline float AimErrorRange(CAIObjectParameters *parameters) { return parameters->accuracyFar; }

void CAITargeting::UpdatePostionOffsetMin() {
    const float scale = 0.05f;
    CVector3 &offset = positionOffsetMin;
    float low = 0.25f;
    float high = 0.5f;
    positionOffsetMin.x = MathFunRandomRealSigned(AimErrorRange(parameters) * low, AimErrorRange(parameters) * high);
    positionOffsetMin.y = MathFunRandomRealSigned(AimErrorRange(parameters) * low, AimErrorRange(parameters) * high);
    positionOffsetMin.z = MathFunRandomRealSigned(AimErrorRange(parameters) * low, AimErrorRange(parameters) * high);
    offset *= scale;
}

float CAITargeting::GetDistanceToTargetSquaredXYZReal() {
    float distance;
    if (IsNonAITarget()) {
        distance = physics->position.DistanceSquared(modifiedPosition);
    } else {
        CAITarget current = GetTarget();
        distance = physics->position.DistanceSquared(current.aiObject->physics.position);
    }
    return distance;
}

// Each AI object counts the objects targeting it, and exposes the count to scripts capped at 15.
static inline void AddTargeter(CAIObject *object, int delta) {
    int count = object->targeterCount + delta;
    object->targeterCount = count;
    if (count <= 15)
        object->status.SetVarValue((aistatus_var)6, count);
    else
        object->status.SetVarValue((aistatus_var)6, 15);
}

CAIObject *CAITargeting::SetTarget(CAIObject *object) {
    CAIObject *previous = target.aiObject;
    CAITarget *current = &target;
    if (object == previous) {
        if (!previous) {
            current->Nullify();
            lastSeenSet = 0;
        }
        return target.aiObject;
    }
    visionVisible = 0;
    target.aiObject = object;
    if (object) {
        current->SetAsAITarget(object);
        lastSeenPosition = object->physics.position;
        visionVisible = 1;
        lastSeenSet = 1;
        CalculateTargetPosition();
    } else {
        current->Nullify();
        lastSeenSet = 0;
    }
    if (object)
        AddTargeter(object, 1);
    if (previous)
        AddTargeter(previous, -1);
    return previous;
}

BSObject *CAITargeting::GetTargetScript() const {
    return target.GetScriptObject();
}
bool CAITargeting::IsNonAITarget() const {
    const CAITarget &current = target;
    if (current.nonAI) {
        if (current.scriptObject)
            return true;
    }
    return false;
}

bool CAITargeting::HasValidTarget() const {
    return this && GetTarget().HasTarget();
}

void CAITargeting::SetNonAITarget(BSObject *object) {
    target.Nullify();
    if (object) {
        target.SetAsNonAITarget(object);
        WeakPtr<BSGO_Basic, 8> &gameObject = object->gameObject;
        if (gameObject && gameObject->GetSceneNode()) {
            gameObject->GetSceneNode()->GetPosition(targetMotion.value);
            modifiedPosition = targetMotion.value;
            lastSeenPosition = targetMotion.value;
            lastSeenSet = 1;
        } else if (object->nativeObject) {
            object->nativeObject->GetPosition(targetMotion.value);
            modifiedPosition = targetMotion.value;
            lastSeenPosition = targetMotion.value;
            lastSeenSet = 1;
        }
        AI::Log(sceneNode->GetAIObject(), "Setting Non-AI Target at position %f %f %f\n",
                modifiedPosition.x, modifiedPosition.y, modifiedPosition.z);
    }
}

void CAITargeting::ChooseSniperAimMode(AIFILTER_WEAPON_AIM_MODE *mode) {
    if (*mode == WeaponAimModeUnset) {
        if (MathFunTestPercent(MathFunGetRandomPercent(), 10))
            *mode = WeaponAimMode1;
        else
            *mode = WeaponAimMode2;
    }
}

void CAITargeting::AdjustForSniperAimMode(CVector3 *point, AIFILTER_WEAPON_AIM_MODE mode) {
    switch ((int)mode) {
    case 1:
    default:
        point->z += 1.2f;
        break;
    case 2:
        point->z += 1.0f;
        break;
    }
    if (GetTarget().aiObject && GetTarget().aiObject->IsCrouching())
        point->z += -0.8f;
}

void CAITargeting::ChooseBazookaAimMode(AIFILTER_WEAPON_AIM_MODE *mode) {
    if (*mode == WeaponAimModeUnset) {
        long long value = MathFunGetRandomPercent();
        if (MathFunTestPercent(value, 10))
            *mode = WeaponAimMode6;
        // Both successful tests select mode 6 in the original.
        else if (MathFunTestPercent(value, 80))
            *mode = WeaponAimMode6;
        else
            *mode = WeaponAimMode8;
    }
}

void CAITargeting::AdjustForBazookaAimMode(CVector3 *point, AIFILTER_WEAPON_AIM_MODE mode) {
    switch ((int)mode) {
    case 6:
    default:
        point->z += 0.5f;
        if (GetTarget().aiObject && GetTarget().aiObject->IsCrouching())
            point->z += -0.8f;
        break;
    case 7:
        point->z += -0.5f;
        break;
    case 8:
        point->z += 0.5f;
        point->x += 1.25f;
        point->y += 1.25f;
        break;
    }
}

float CAITargeting::TestGrenadeShot(float) {
    const CVector3 &aimPoint = modifiedPosition;
    float distance = physics->position.DistanceXY(aimPoint);
    if (distance < 10.0f)
        return -1.0f;
    distance *= 0.95f;
    float height = aimPoint.z - (physics->position.z + 0.5f);
    float slopeHeight = distance * 0.5773671865f;
    if (height > slopeHeight)
        return -1.0f;
    float speed = sqrtf(distance * distance / (slopeHeight - height) * 0.001363837742f);
    float vertical = speed * 0.5773671865f;
    float duration = vertical + vertical;
    float peak = vertical * vertical * 183.3062592f;
    CVector3 start, midpoint;
    start = physics->position;
    CVector3 &origin = start;
    origin.z += 0.5f;
    midpoint.z = peak;
    midpoint.y = distance * 0.5f;
    midpoint.x = 0.0f;
    midpoint.RotateAboutZ(physics->eulerDirection.angles.z);
    midpoint += start;
    if (CAIFilterGlobal::CheckCollisionLineToEnvironment(start, midpoint, sceneNode, 0))
        return -1.0f;
    start = aimPoint;
    if (CAIFilterGlobal::CheckCollisionLineToEnvironment(midpoint, start, sceneNode, 0))
        return -1.0f;
    float error = parameters->accuracyFar;
    if (!(error <= 2.0f))
        error = 2.0f;
    duration += MathFunRandomRealSigned(0.0f, duration * error * 0.05f);
    return duration * 600.0f;
}

// Stand-in. Proven: the original's constant pool holds these four values, in this order, and no surviving function uses
// them, so the linker removed one. CAIObject::ChooseGrenadeShot and Frontline make the same tries. Guessed: that
// this one was a member, and its name.
int CAITargeting::ChooseGrenadeShot(int throws, float &shot) {
    if (target.HasTarget()) {
        if ((throws & 1) && (shot = TestGrenadeShot(0.3490659f)) != -1.0f)
            return 1;
        if ((throws & 2) && (shot = TestGrenadeShot(0.78539824f)) != -1.0f)
            return 2;
        if ((throws & 4) && (shot = TestGrenadeShot(0.087266475f)) != -1.0f)
            return 4;
    }
    return 0;
}

// Stand-in: a -0.5f follows, which nothing uses either. Its name, body and exact place are unknown.
static float RemovedFunction() { return -0.5f; }

void CAITargeting::AdjustAimPosition(CVector3 *point, int type, AIFILTER_WEAPON_AIM_MODE *mode) {
    // The separate arms preserve the target-copy temporaries in this dispatch.
    switch (type) {
    case 4:
        ChooseSniperAimMode(mode);
        AdjustForSniperAimMode(point, *mode);
        break;
    case 8:
        point->z += 1.0f;
        if (GetTarget().aiObject && GetTarget().aiObject->IsCrouching())
            point->z += -0.8f;
        break;
    case 5:
        point->z += 1.0f;
        if (GetTarget().aiObject && GetTarget().aiObject->IsCrouching())
            point->z += -0.8f;
        break;
    case 6:
        ChooseBazookaAimMode(mode);
        AdjustForBazookaAimMode(point, *mode);
        break;
    case 7:
        break;
    case 21:
        point->z += 1.2f;
        if (GetTarget().aiObject && GetTarget().aiObject->IsCrouching())
            point->z += 1.2f;
        break;
    case 0:
    default:
        point->z += 1.0f;
        if (GetTarget().aiObject && GetTarget().aiObject->IsCrouching())
            point->z += -0.8f;
        break;
    }
}

bool CAITargeting::GetTargetGuessPosition(CVector3 &out) {
    if (lastSeenSet) {
        GetLastSeenTargetPosition(out);
        return true;
    }
    return false;
}

void CAITargeting::GetAdjustedAimTargetPosition(CVector3 &out) {
    bool found = false;
    if (target.HasTarget()) {
        if (!GetTarget().aiObject) {
            if (lastSeenSet) {
                GetLastSeenTargetPosition(out);
                out.z += 1.0f;
                found = true;
            }
        } else {
            GetModifiedTargetPosition(out);
            found = true;
        }
    }
    if (!found) {
        const CVector3 &position = physics->position;
        const CVector3 &forward = physics->axes.axis1;
        out.x = position.x + forward.x;
        out.y = position.y + forward.y;
        out.z = position.z + forward.z;
        out.z += 1.0f;
    }
}

bool CAITargeting::DoBlindFire() {
    int percent = 0;
    switch (blindFireMode) {
    case 0: percent = 10; break;
    case 1: percent = 25; break;
    case 2: percent = 50; break;
    }
    return MathFunRandomRealSigned(0.0f, 100.0f) > percent;
}

typedef _STL::map<int, _LocationTargetInfo> TargetMap;
TargetMap g_registered_targets;

void CAITargeting::ResetLocationTargets() { g_registered_targets.clear(); }

void CAITargeting::RegisterLocationTarget(int id, bool enabled, ETeam team, BSObject *object) {
    _LocationTargetInfo info;
    info.enabled = enabled;
    info.team = team;
    info.object = object;
    if (id == -1)
        g_registered_targets[(int)object] = info;
    else
        g_registered_targets[id] = info;
}

void CAITargeting::DeRegisterLocationTarget(int id) {
    TargetMap::iterator found(0);
    found = g_registered_targets.find(id);
    if (found != g_registered_targets.end()) {
        g_registered_targets.erase(found);
        for (CAIObject *object = CAIObject::GetGlobalListStart(); object; object = object->nextGlobal) {
            CAITargeting *targeting = &object->targeting;
            if (targeting && targeting->IsNonAITarget()) {
                CAITarget target = targeting->GetTarget();
                if ((int)target.scriptObject == id) {
                    BSObjectTriggerEvent(object->scriptObject, 65, 0, 0, true);
                    targeting->SetNonAITarget(0);
                }
            }
        }
    }
}

_LocationTargetInfo CAITargeting::GetLocationTarget(int id) {
    _LocationTargetInfo missing;
    missing.object = 0;
    TargetMap::iterator found(0);
    found = g_registered_targets.find(id);
    if (found == g_registered_targets.end())
        return missing;
    return (*found).second;
}

CVector3 CAITarget::GetPosition() const {
    if (nonAI) {
        CVector3 result;
        if (scriptObject->gameObject && scriptObject->gameObject->GetSceneNode())
            scriptObject->gameObject->GetSceneNode()->GetPosition(result);
        else
            scriptObject->nativeObject->GetPosition(result);
        return result;
    }
    return aiObject->physics.position;
}

CVector3 CAITarget::GetForward() const {
    if (nonAI) {
        CVector3 result;
        if (scriptObject->gameObject && scriptObject->gameObject->GetSceneNode())
            scriptObject->gameObject->GetSceneNode()->GetForward(result);
        else
            scriptObject->nativeObject->GetForward(result);
        return result;
    }
    return aiObject->physics.axes.axis1;
}

bool CAITarget::Matches(const CAITarget &other) {
    if (nonAI == other.nonAI) {
        if (nonAI && scriptObject == other.scriptObject)
            return true;
        if (aiObject == other.aiObject)
            return true;
    }
    return false;
}
BSObject *CAITarget::GetScriptObject() const {
    if (nonAI)
        return scriptObject;
    if (aiObject) {
        return aiObject->scriptObject;
    } else {
        return 0;
    }
}

void CAITarget::SetAsNonAITarget(BSObject *object) {
    scriptObject = object;
    aiObject = 0;
    nonAI = 1;
}
void CAITarget::Nullify() {
    aiObject = 0;
    scriptObject = 0;
    nonAI = 0;
}
void CAITarget::SetAsAITarget(CAIObject *object) {
    aiObject = object;
    scriptObject = 0;
    nonAI = 0;
}
CAITarget::CAITarget(CAIObject *object) {
    aiObject = object;
    scriptObject = 0;
    nonAI = 0;
}
CAITarget::CAITarget() {
    aiObject = 0;
    scriptObject = 0;
    nonAI = 0;
}
