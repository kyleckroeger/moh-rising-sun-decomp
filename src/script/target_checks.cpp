// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptRuntime.h"
#include "ScriptSchedule.h"
#include "SceneNode.h"
#include "AITargeting.h"
#include "TriggerObject.h"
extern "C" float sqrtf(float);

int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);

bool DoDistanceToTarget(BSObject *object, int nearSquared, int farSquared, int, int, int, int *value, int *delay) {
    CAIObject *ai = object->gameObject->GetSceneNode()->GetAIObject();
    if (!ai->targeting.HasValidTarget()) {
        g_DistanceToTargetSchedule.Unregister(object);
        BSObjectTriggerEvent(object, 67, 0, object, true);
        return 0;
    }
    float squared = ai->targeting.GetDistanceToTargetSquaredXYZReal();
    if (!(squared <= nearSquared || squared >= farSquared))
        return 0;
    int distance = (int)sqrtf(squared);
    *delay = 0;
    *value = distance;
    return 1;
}

long long MathFunRandomI64(long long, long long);

bool DoTargetSearch(BSObject *object, int mode, int, int, int, int, int *value, int *delay) {
    CAIObject *ai = object->gameObject->GetSceneNode()->GetAIObject();
    CAITarget target;
    int found = 0;
    switch (mode) {
    case 2:
        found = ai->CheckFieldOfViewModeList(target);
        break;
    case 3:
        found = ai->CheckLineOfSightModeList(target);
        break;
    }
    if (found) {
        BSObject *script = target.GetScriptObject();
        *delay = MathFunRandomI64(1, 9) * object->nativeObject->GetInt("ReactionDelay");
        *value = (int)script;
        return 1;
    }
    return 0;
}

bool DoTargetCheck(BSObject *object, int mode, int range, int target, int, int, int *, int *delay) {
    // The assignment returns a vector by value. Both copies are stored even
    // though the test below uses only the XY components of the original pair.
    CVector3 origin, position, copy;
    ISceneNode *node = object->gameObject->GetSceneNode();
    CAIObject *ai = node->GetAIObject();
    bool result = true;
    switch (mode) {
    case 1: {
        ISceneNode *other = ((BSObject *)target)->gameObject->GetSceneNode();
        if (other) {
            other->GetPosition(position);
            copy = position;
            node->GetPosition(origin);
            float x = origin.x - position.x;
            float y = origin.y - position.y;
            result = x * x + y * y > range * range;
        }
        break;
    }
    case 2:
        if (ai->CheckFieldOfViewModeObject())
            result = 0;
        break;
    case 3:
        if (ai->targeting.IsNonAITarget()) {
            CVector3 last = ai->targeting.lastSeenPosition;
            if (((CAIObjectInterface *)ai)->IsObjectInLineOfSight(last, range, false, 0))
                result = 0;
        } else if (ai->CheckLineOfSightModeObject())
            result = 0;
        break;
    case 5:
        if (!ai->CheckLineOfSightModeObject())
            result = 0;
        break;
    }
    *delay = 0;
    return result;
}

bool DoCorpseSearch(BSObject *object, int, int, int, int, int, int *value, int *delay) {
    CAIObject *ai = object->gameObject->GetSceneNode()->GetAIObject();
    CAITarget target;
    if (ai->CheckFieldOfViewCorpse(target)) {
        BSObject *script = target.GetScriptObject();
        *delay = 0;
        *value = (int)script;
        return 1;
    }
    return 0;
}
