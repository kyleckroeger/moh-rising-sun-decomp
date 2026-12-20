// AI-assisted partial reconstruction from GR8E69. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "profile.h"
#include "AITargeting.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include <map>

typedef _STL::map<int, _LocationTargetInfo> TargetMap;
extern TargetMap g_registered_targets;

int CAIObject::SearchNonAITargetsInFieldOfView(CAITarget &out) {
    _LocationTargetInfo info;
    CVector3 point;
    TargetMap::iterator it;
    info.object = 0;
    for (it = g_registered_targets.begin(); it != g_registered_targets.end(); it++) {
        info = it->second;
        BSObject *object = info.object;
        if (!object)
            continue;
        ISceneNode *node = 0;
        WeakPtr<BSGO_Basic, 8> &game = object->gameObject;
        if (game && game->GetSceneNode()) {
            node = game->GetSceneNode();
            node->GetPosition(point);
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
#endif
