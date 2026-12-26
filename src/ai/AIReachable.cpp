// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AITargeting.h"
#include "AIFilterGlobal.h"
#include "SceneNode.h"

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
