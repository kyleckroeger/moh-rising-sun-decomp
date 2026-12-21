// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "SceneObjects.h"
#include "AITargeting.h"
#include "ScriptRuntime.h"

static inline BSObject *ScriptTarget(const CAITarget &target) { return target.scriptObject; }

void CSoldierObject::UpdateAI(float dt) {
    {
        CVector3 right, front, up, origin;
        right = defaultEmitterMatrix.GetRight();
        front = defaultEmitterMatrix.GetFront();
        up = defaultEmitterMatrix.GetUp();
        ((ISceneNode *)this)->GetPosition(origin);
        right *= upperTranslation.x;
        front *= upperTranslation.y;
        up *= upperTranslation.z;
        origin += right;
        origin += front;
        origin += up;
        defaultEmitterMatrix.SetPos(origin);
    }

    CAIObject *ai = (CAIObject *)aiObject;
    BSObject *script = ScriptTarget(ai->targeting.GetTarget());
    CAIObjectInterface *target = (CAIObjectInterface *)ai->targeting.GetTarget().aiObject;
    if (script && script->gameObject)
        ((WeakPtr<ISceneNode, 8> *)((CAnimObject *)this)->weakNode)->Assign(script->gameObject->GetSceneNode());
    else if (target)
        ((WeakPtr<ISceneNode, 8> *)((CAnimObject *)this)->weakNode)->Assign(target->GetSceneNode());
    else
        ((WeakPtr<ISceneNode, 8> *)((CAnimObject *)this)->weakNode)->Assign(0);
    ((CAIObjectInterface *)aiObject)->Update(dt);
}
