// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "profile.h"
#include "AITargeting.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include <map>

typedef _STL::map<int, _LocationTargetInfo> TargetMap;
extern TargetMap g_registered_targets;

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
