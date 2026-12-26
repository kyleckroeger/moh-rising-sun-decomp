// AI-assisted reconstruction from GR8E69. See docs/Weapons.md.
#include "CameraShake.h"
#include "SceneObjects.h"

namespace EALA {
namespace Character {
// Method-only views. See CharacterSkeleton.h for the partition storage.
class Skeleton::Partition {
  public:
    bool Initialized() const;
    void Initialize(const Skeleton *, int, bool);
    Partition &operator+=(const char *);
};
class Choreographer {
  public:
    void Disable(Skeleton::Partition *);
    void SetState(const char *, EALA::Task *, float, const Skeleton::Partition *);
};
}
}

using EALA::Character::Skeleton;
using EALA::Character::Choreographer;

int CPlayerWeaponObject::SetAnimationState(const char *name, int value) {
    if (!((ISceneNode *)this)->IsDrawEnabled())
        return 0;
    CAnimObject *object = (CAnimObject *)this;
    ((Choreographer *)object->choreographer)->Disable(&m_partitionT11Hopper);
    return object->CAnimObject::SetAnimationState(name, value);
}

int CPlayerWeaponObject::SetAnimationState(const char *name, EALA::Task *task) {
    if (!((ISceneNode *)this)->IsDrawEnabled())
        return 0;
    CAnimObject *object = (CAnimObject *)this;
    ((Choreographer *)object->choreographer)->Disable(&m_partitionT11Hopper);
    return object->CAnimObject::SetAnimationState(name, task);
}

int CPlayerWeaponObject::SetAnimationState(const char *name, int value, Partition which) {
    if (!((ISceneNode *)this)->IsDrawEnabled())
        return 0;
    CAnimObject *object = (CAnimObject *)this;
    Skeleton::Partition *part = 0;
    switch (which) {
    case PartitionDefault:
        break;
    case PartitionAlternate:
        part = &m_partitionT11Hopper;
        break;
    }
    if (part && !m_partitionT11Hopper.Initialized()) {
        m_partitionT11Hopper.Initialize((Skeleton *)object->skeleton, 1, true);
        m_partitionT11Hopper += "jo_Hop";
        m_partitionT11Hopper += "jo_Strip1";
        m_partitionT11Hopper += "jo_Strip2";
        m_partitionT11Hopper += "jo_Strip3";
        m_partitionT11Hopper += "jo_Strip4";
        m_partitionT11Hopper += "jo_Strip5";
        m_partitionT11Hopper += "jo_Strip6";
    }
    object->stateTask.event = value;
    object->stateTask.owner = object;
    ((Choreographer *)object->choreographer)->SetState(name, (EALA::Task *)&object->stateTask, 0.25f, part);
    return 0;
}
