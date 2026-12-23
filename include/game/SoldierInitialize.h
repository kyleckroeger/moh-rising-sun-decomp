// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#ifndef GAME_SOLDIER_INITIALIZE_H
#define GAME_SOLDIER_INITIALIZE_H
#pragma interface
#include "CameraShake.h"
#include "EAGLAnim/AnimCore.h"
#include "CharacterShadow.h"
#include "AnimatedVolume.h"
#include "BoxSetters.h"
#include "../game-containers/EALAResource.h"
#include <stdlib.h>
#include <string.h>

void *AllocateBoxVolume();

namespace EALA {
namespace Character {
// Scoped views of the data and partition members in CharacterSkeleton.h.
class SkeletonData : public Resource {
  public:
    const EAGLAnim::Skeleton *GetSkeleton() const { return skeleton; }
    void *file;
    EAGLAnim::Skeleton *skeleton;
};

class Skeleton::Partition {
  public:
    virtual ~Partition() {}
    bool Initialized() const;
    void Initialize(const Skeleton *, int, bool);
    Partition &operator+=(const char *);
    Partition operator~() const;
    Resource::Pointer<SkeletonData> data;
    EAGLAnim::BoneMask mask;
    int field_24;
    bool field_28;
};

class Choreographer {
  public:
    class PoseModifier;
    void AddPoseModifier(PoseModifier *);
};
}
}

namespace SoldierSetup {
using EALA::Character::Skeleton;
using EALA::Character::Choreographer;
using EALA::Character::AimModifier;

// The shared soldier header only declares the raw partition storage.
#define SOLDIER_LOWER (*(EALA::Character::Skeleton::Partition *)CSoldierObject::m_partitionLower)
#define SOLDIER_UPPER (*(EALA::Character::Skeleton::Partition *)CSoldierObject::m_partitionUpper)
#define SOLDIER_LIPSYNCH (*(EALA::Character::Skeleton::Partition *)CSoldierObject::m_partitionLipsynch)

static inline void SetFullHeight(CVolBox &box, float size) { box.SetHeight(size * 0.5f); }
static inline void SetCenter(CVolSphere &sphere, const CVector3 &center) { sphere.center = center; }

static inline const EAGLAnim::Skeleton *AnimSkeleton(const Skeleton *skeleton) {
    const EALA::Resource::Pointer<EALA::Character::SkeletonData> &data =
        *(const EALA::Resource::Pointer<EALA::Character::SkeletonData> *)skeleton;
    return data.IsValid() ? data->GetSkeleton() : 0;
}

}

#endif
