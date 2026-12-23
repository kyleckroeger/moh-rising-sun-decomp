// Codex-assisted adaptation from Frontline src/game/AIFilter.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#include "MechanicCollisionChecker.h"

bool MechanicCollisionChecker::Visit(ISceneNode &node) {
    bool result = &node == skipA;
    if (result)
        return false;
    result = &node == skipB;
    if (result)
        return false;
    result = false;
    CCollision collision;
    EClsnId id = node.GetCollisionId();
    bool valid = false;
    if (id != -1 && id != 16 && id != 22 && id != 14)
        valid = true;
    if (ignoreScript)
        valid &= id != 15 && id != 17;
    if (valid) {
        IVolume *volume = (IVolume *)node.GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        if (volume && volume->TestCollision(fiber, collision, false) != 1) {
            if (!(distance <= 0.0f)) {
                float hit = distance * collision.depth;
                if (!(hit >= nearest))
                    nearest = hit;
            }
            return stopAtFirstHit;
        }
    }
    return result;
}
