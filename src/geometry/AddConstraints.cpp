// AI-assisted reconstruction of GR8E69. See docs/research/scene-constraints.md.
#include "CollisionConstraints.h"
#include "Volume.h"

static inline void FlipNormal(CVector3 &normal) {
    normal.x = -normal.x;
    normal.y = -normal.y;
    normal.z = -normal.z;
}

bool CClsnConstraintsBase::AddConstraints(Constraints &out, const CCollision &collision, bool flip) {
    for (const SClsnContact *contact = collision.contacts; contact; contact = contact->next) {
        CVector3 normal(contact->normal);
        if (flip)
            FlipNormal(normal);
        SClsnConstraint constraint(normal, contact->separation);
        if (out.count >= out.capacity)
            return false;
        SClsnConstraint copy;
        copy = constraint;
        out.push_back(copy);
    }
    return true;
}
