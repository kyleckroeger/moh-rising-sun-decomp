// AI-assisted reconstruction from GR8E69. See docs/Collision.md.
#include "WorldVolume.h"
#include "CDBObject.h"

template <class T>
EClsnState CWorldVolume::TestCollisionWithSubVolumes(const T &other, CCollision &collision,
                                                    bool flag) const {
    EClsnState result = (EClsnState)1;
    for (dwi::list_iter<const CCDBObject *> it = subVolumes.begin(); it != subVolumes.end(); ++it) {
        const CCDBObject *object = *it;
        CCollision candidate(collision);
        candidate.ClearContacts();
        EClsnState state = object->TestCollision(other, candidate, flag);
        if (!collision.contactCount && candidate.lineTest)
            collision.lineTest = candidate.lineTest;
        if (collision.lineTest) {
            // The target skips a greater depth. Unordered values still replace the result.
            if (state != 1 && !(candidate.depth > collision.depth)) {
                collision = candidate;
                result = state;
            }
        } else if (state >= result) {
            result = state;
            collision += candidate;
        }
    }
    return result;
}

template EClsnState CWorldVolume::TestCollisionWithSubVolumes(const CVolBox &, CCollision &, bool) const;
template EClsnState CWorldVolume::TestCollisionWithSubVolumes(const CVolSphere &, CCollision &, bool) const;
template EClsnState CWorldVolume::TestCollisionWithSubVolumes(const CVolCapsule &, CCollision &, bool) const;
template EClsnState CWorldVolume::TestCollisionWithSubVolumes(const CLine3 &, CCollision &, bool) const;
template EClsnState CWorldVolume::TestCollisionWithSubVolumes(const CVolFiber &, CCollision &, bool) const;
template EClsnState CWorldVolume::TestCollisionWithSubVolumes(const CAnimatedVolume &, CCollision &, bool) const;
