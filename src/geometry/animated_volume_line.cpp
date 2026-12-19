// AI-assisted adaptation of CC0 Frontline research, verified against GR8E69.
// See docs/research/frontline-gameplay.md.
#ifdef DECOMP_COMPARE
#include "AnimatedVolume.h"
#include "Capsule.h"
#include "SceneObjects.h"

extern "C" double fabs(double);

// The character serializer and scene object views currently declare separate
// Opcode interfaces. Only the count and two entry words are used here.
// See CharacterCollisionData.h for the serialized record.
struct LineCollisionData {
    unsigned short unknown_00;
    unsigned char count;
    struct Entry {
        unsigned int words[15];
        int priority, feature;
        unsigned char name[8];
    } entries[1];
};

EClsnState CAnimatedVolume::TestCollision(const CLine3 &line, CCollision &collision, bool flag) const {
    CCollision sphereCollision(collision);
    if (CVolSphere::TestCollision(line, sphereCollision, false) == 1) {
        if (flag)
            collision.RaiseResult(1);
        return (EClsnState)1;
    }

    int indices[64];
    float depths[64];
    CCollision hits[64];
    int count = 0;
    if (!collisionFlag) {
        CMatrix transform;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        ((ISceneNode *)unknown_30)->GetTMLocalToWorld(transform);
        ((CAnimatedVolume *)this)->TransformSubVols(unknown_30->JointMatrices(),
                                                   *(unsigned int *)(unknown_30->skeleton + 0x38), transform);
    }
    for (int i = 0; i < ((const LineCollisionData *)data)->count; i++) {
        if (subVolumes[i].TestCollision(line, hits[i], true) == 2) {
            indices[count] = i;
            depths[count++] = hits[i].depth;
        }
    }

    int best = -1;
    int priority = 0;
    int feature = 0;
    float bestDepth = 1.0e30f;
    for (int j = 0; j < count; j++) {
        int index = indices[j];
        int rank = ((const LineCollisionData *)data)->entries[(unsigned char)index].priority;
        bool better = false;
        if (rank > priority)
            better = true;
        else if (rank == priority && !((float)fabs(depths[j]) >= bestDepth))
            better = true;
        if (better) {
            best = index;
            bestDepth = depths[j];
            priority = rank;
            feature = ((const LineCollisionData *)data)->entries[(unsigned char)best].feature;
        }
    }
    int result;
    if (best == -1) {
        if (flag)
            collision.RaiseResult(1);
        result = 1;
    } else {
        const CCollision &hit = hits[best];
        collision.depth = hit.depth;
        collision.lineTest = hit.lineTest;
        result = hit.result;
        if (flag) {
            collision.RaiseResult(result);
            if (result == 2) {
                SClsnContact contact;
                contact.separation = hit.contacts->separation;
                contact.normal = hit.contacts->normal;
                contact.position = hit.contacts->position;
                contact.feature = feature;
                // The original leaves contact.subVolume untouched.
                collision.AddContact(contact);
            }
        }
    }
    if (result == 1) {
        ((CAnimObjectInterface *)unknown_30)->LineAlmostCollided(
            ((ISceneNode *)(((ISceneNode *)collision.first)->AsBullet() ? collision.first : collision.second))->AsBullet());
    }
    return (EClsnState)result;
}
#endif
