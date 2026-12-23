// AI-assisted reconstruction from GR8E69. See docs/Targeting.md.
#include "profile.h"
#include "AITargeting.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include <map>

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
    CAIObject *self = (CAIObject *)this;
    CAIObject *start = CAIObject::GetGlobalListStart();
    float score = 0.0f;
    CAIObject *best = 0;
    _LocationTargetInfo selection;
    selection.object = 0;
    CVector3 point, eye;
    ScoreCurrentTarget(self, best, score,
        self->targeting.GetTarget().aiObject &&
        self->targeting.GetTarget().aiObject->GetAIStatusVar((aistatus_var)0) > 0 &&
        self->targeting.GetTarget().aiObject->GetAIStatusVar((aistatus_var)11) != 15);

    for (CAIObject *other = start; other; other = other->nextGlobal) {
        if (other == self || other == best || !self->IsValidTargetTeam(other->team))
            continue;
        if (other->GetAIStatusVar((aistatus_var)0) <= 0 || other->GetAIStatusVar((aistatus_var)11) == 15)
            continue;
        float candidate = ScoreTarget(other, self);
        if ((!best || !(candidate >= score)) && self->IsObjectInLineOfSight(CAITarget(other), range)) {
            score = candidate;
            best = other;
        }
    }
    if (self->targeting.IsNonAITarget()) {
        // IsNonAITarget has already checked the script pointer.
        BSObject *object = self->targeting.GetTarget().scriptObject;
        selection.object = object;
        self->GetLocation(&eye);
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
        if (self->IsValidTargetTeam(info.team)) {
            target.SetAsNonAITarget(info.object);
            self->GetLocation(&eye);
            if (!(ScoreTargetByDistance(point, eye) >= score) && (!best || !info.enabled) &&
                ((CAIObjectInterface *)self)->IsObjectInLineOfSight(point, range, false, &target))
                selection = it->second;
        }
    }
    if (selection.object) {
        self->targeting.SetNonAITarget(selection.object);
        return (int)selection.object;
    }
    if (best) {
        self->targeting.SetTarget(best);
        if (((CAIObjectInterface *)best)->GetSceneNode())
            return ((CAIObjectInterface *)best)->GetSceneNode()->GetScriptObject();
    }
    self->targeting.SetTarget(0);
    return 0;
}
