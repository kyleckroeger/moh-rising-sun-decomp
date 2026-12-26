// AI-assisted reconstruction from GR8E69 animated_volume.cpp.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "Sphere.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "AnimatedVolume.h"
#include "Box.h"
#include "CDBObject.h"
#include "CSGVolume.h"
#include "Capsule.h"
#include "CharacterCollisionBox.h"
#include "Fiber.h"
#include "SceneObjects.h"
#include "WorldVolume.h"

namespace EALA {
namespace Character {
class Skeleton {
  public:
    int FindJoint(const char *) const;
};
// The runtime form of the record: see CharacterCollisionData.h for the serialized one.
struct CollisionData {
    unsigned short unknown;
    unsigned char count;
    unsigned int GetCount() const { return count; }
    CollisionBox entries[1];
    const CollisionBox &GetBox(unsigned char i) const { return entries[i]; }
};
} // namespace Character
} // namespace EALA

inline void *operator new[](unsigned int n, const char *label) {
    return DWI_alloc(label, n, 1024);
}

// The class allocates through AllocateAnimatedVolume and frees through FreeAnimatedVolume.
CAnimatedVolume::CAnimatedVolume() {
    data = 0;
    collisionFlag = 0;
    unknown_30 = 0;
    subVolumes = 0;
    subVolumeCount = 0;
}

CAnimatedVolume::~CAnimatedVolume() { delete[] subVolumes; }

void CAnimatedVolume::Set(EALA::Character::CollisionData *collisionData) {
    data = collisionData;
    collisionFlag = 0;
}

// Stand-ins: here .rodata holds two 1.0f that no surviving function uses, so the linker removed two functions, each
// probably handling a vector. What they did is unknown.
static CVector3 RemovedFunction1(const CAnimatedVolume &volume) { return volume.center; }
static CVector3 RemovedFunction2(const CAnimatedVolume &volume) { return volume.center; }

void CAnimatedVolume::TransformSubVols(const CMatrix *joints, unsigned int, const CMatrix &world) {
    CMatrix transform(world);
    if (data) {
        if (!subVolumes || subVolumeCount != data->count) {
            if (subVolumes) {
                delete[] subVolumes;
            }
            subVolumes = new ("source/volume/animated_volume.cpp:74") CVolBox[data->count];
            subVolumeCount = data->count;
        }
        for (int i = 0; i < (int)data->GetCount(); ++i) {
            int joint =
                ((EALA::Character::Skeleton *)unknown_30->skeleton)->FindJoint(data->GetBox(i).jointName);
            CMatrix matrix(joints[joint]);
            matrix.TibToMOHFL();
            CVolBox local;
            local.TransformedCopy(data->GetBox(i).GetVolumeBox(), matrix);
            subVolumes[i].TransformedCopy(local, transform);
        }
    }
    collisionFlag = 1;
}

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
        ((ISceneNode *)unknown_30)->GetTMLocalToWorld(transform);
        const unsigned char *skeleton = unknown_30->skeleton;
        ((CAnimatedVolume *)this)->TransformSubVols(*(CMatrix **)(skeleton + 0x34), *(unsigned int *)(skeleton + 0x38),
                                                   transform);
    }
    for (int i = 0; i < data->count; i++) {
        if (subVolumes[i].TestCollision(line, hits[i], true) == 2) {
            indices[count] = i;
            depths[count++] = hits[i].depth;
        }
    }

    int best = -1;
    int priority = 0;
    float bestDepth = 1.0e30f;
    int feature = 0;
    for (int j = 0; j < count; j++) {
        int index = indices[j];
        int rank = data->GetBox(index).priority;
        bool better = false;
        if (rank > priority)
            better = true;
        else if (rank == priority && !((float)fabs(depths[j]) >= bestDepth))
            better = true;
        if (better) {
            best = index;
            bestDepth = depths[j];
            priority = rank;
            feature = data->GetBox(best).feature;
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
                const SClsnContact *first = hit.contacts;
                SClsnContact contact;
                contact.separation = first->separation;
                contact.normal = first->normal;
                contact.position = first->position;
                contact.feature = feature;
                // The original leaves contact.subVolume untouched.
                collision.AddContact(contact);
            }
        }
    }
    if (result == 1) {
        ((CAnimObjectInterface *)unknown_30)->LineAlmostCollided(
            ((ISceneNode *)collision.first)->AsBullet() ? ((ISceneNode *)collision.first)->AsBullet() : ((ISceneNode *)collision.second)->AsBullet());
    }
    return (EClsnState)result;
}

// Tests that run as a sphere or swap the order, then Create and TransformedCopy.
EClsnState CAnimatedVolume::TestCollision(const IVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CAnimatedVolume::TestCollision(const CVolBox &other, CCollision &collision, bool flag) const {
    return CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CAnimatedVolume::TestCollision(const CVolSphere &other, CCollision &collision, bool flag) const {
    return CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CAnimatedVolume::TestCollision(const CVolCapsule &other, CCollision &collision, bool flag) const {
    return CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CAnimatedVolume::TestCollision(const CCDBObject &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CAnimatedVolume::TestCollision(const CVector3 &other, CCollision &collision, bool flag) const {
    return CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CAnimatedVolume::TestCollision(const CPlane &other, CCollision &collision, bool flag) const {
    return CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CAnimatedVolume::TestCollision(const CTriangle &other, CCollision &collision, bool flag) const {
    return CVolSphere::TestCollision(other, collision, flag);
}

EClsnState CAnimatedVolume::TestCollision(const CVolFiber &other, CCollision &collision, bool flag) const {
    collision.lineTest = 1;
    return TestCollision(other.GetLine(), collision, flag);
}

EClsnState CAnimatedVolume::TestCollision(const CWorldVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CAnimatedVolume::TestCollision(const CCSGVolume &other, CCollision &collision, bool flag) const {
    collision.SwapOrder();
    return other.TestCollision(*this, collision, flag);
}

EClsnState CAnimatedVolume::TestCollision(const CAnimatedVolume &other, CCollision &collision, bool flag) const {
    return CVolSphere::TestCollision((const CVolSphere &)other, collision, flag);
}

IVolume *CAnimatedVolume::Create() const { return new CAnimatedVolume; }

void CAnimatedVolume::TransformedCopy(const IVolume &other, const CMatrix &matrix) {
    CVolSphere::TransformedCopy(other, matrix);
    const CAnimatedVolume &volume = (const CAnimatedVolume &)other;
    data = volume.data;
    collisionFlag = 0;
    unknown_30 = volume.unknown_30;
}
