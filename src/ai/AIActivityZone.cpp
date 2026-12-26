// AI-assisted GR8E69 reconstruction. See docs/Behaviors.md.
#include "profile.h"
#include "DwiContainers.h"
#include <map>
#include "CAIActivityZone.h"
#include "SceneNode.h"

CAIActivityZone::CAIActivityZone() {
    mode = 0;
    node = 0;
    radius = 0.0f;
}

CAIActivityZone::~CAIActivityZone() { node = 0; }

int CAIActivityZone::IsPointUsable(const CVector3 &position) {
    float distance;
    switch (mode) {
    case 0:
    default:
        return 1;
    case 1: {
        CVector3 target;
        CVector3 *where = &target;
        node->GetPosition(*where);
        distance = position.Distance(*where);
        break;
    }
    case 2:
        distance = position.Distance(point);
        break;
    }
    return distance < radius;
}

void CAIActivityZone::UseMovingTarget(ISceneNode *target, float newRadius) {
    node = target;
    radius = newRadius;
    mode = 1;
}

void CAIActivityZone::Disable() {
    node = 0;
    mode = 0;
}

// Stand-in. Proven: the original's constant pool ends with one more 1.0f, and no surviving function uses it, so the linker
// removed one. Its name and body are unknown; most likely an inline member of the class above.
static float RemovedFunction() { return 1.0f; }
