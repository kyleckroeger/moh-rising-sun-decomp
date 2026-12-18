// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"

int CAIAreaPathFinding::StartAStarPathWalk(BSObject *object, EAStarDestinationInfo info) {
    if (!object || !object->gameObject.Get() || !object->gameObject->GetSceneNode() ||
        !object->gameObject->GetSceneNode()->GetAIObject())
        return 0;
    return StartAStarPathWalk(object->gameObject->GetSceneNode()->GetAIObject(), info);
}
