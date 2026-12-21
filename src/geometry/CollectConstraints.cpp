// AI-assisted reconstruction from GR8E69. See docs/research/scene-constraints.md.
#include "CollisionConstraints.h"
#include "Volume.h"
#include "SceneNode.h"

static inline bool Full(const dwi::fast_vec<CClsnConstraintsBase::ActorContact> &actors) {
    return actors.count >= actors.capacity;
}

bool CClsnConstraintsBase::AddConstraints(const CCollision &collision, bool flip) {
    if (flip ? (((ISceneNode *)collision.second)->AsSoldierObject() || ((ISceneNode *)collision.second)->AsPlayerObject())
             : (((ISceneNode *)collision.first)->AsSoldierObject() || ((ISceneNode *)collision.first)->AsPlayerObject())) {
        ActorContact contact;
        contact.actor = (ISceneNode *)(flip ? collision.second : collision.first);
        contact.type = collision.unknown_10b;
        if (Full(actors))
            return false;
        actors.push_back(contact);
        return AddConstraints(second, collision, flip);
    }
    return AddConstraints(first, collision, flip);
}
