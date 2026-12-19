// Codex-assisted adaptation from Frontline src/game/AIFilter.cpp (CC0).
// See docs/research/frontline-mid.md for GR8E69 evidence.
#if defined(DECOMP_COMPARE)
#include "MechanicCollisionChecker.h"

bool MechanicCollisionChecker::Visit(ISceneNode &node) {
    if (&node == skipA)
        return false;
    if (&node == skipB)
        return false;
    CCollision collision;
    EClsnId id = node.GetCollisionId();
    bool test = false;
    if (id != -1 && id != 16 && id != 22 && id != 14)
        test = true;
    if (ignoreScript)
        test &= id != 15 && id != 17;
    if (test) {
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
    return false;
}
#endif
