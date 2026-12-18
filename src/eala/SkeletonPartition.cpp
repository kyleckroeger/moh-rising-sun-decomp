// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "EAGLAnim/Skeleton.h"
#include "CharacterTasks.h"

namespace EALA {
namespace Character {

// Skeleton.cpp's file-local current partition.
extern const Skeleton::Partition *currentPartition
    __asm__("_49_GLOBAL_.N.__Q44EALA9Character8Skeleton9Partition.g_pCurrentPartition");

Skeleton::Partition::Partition() : mask(false) {
    field_24 = 0;
    field_28 = false;
}

void Skeleton::Partition::Initialize(const Skeleton *skeleton, int order, bool flag) {
    data = skeleton->data;
    field_24 = order;
    field_28 = flag;
}

bool Skeleton::Partition::Initialized() const { return data.IsValid(); }

Skeleton::Partition &Skeleton::Partition::operator+=(const char *name) {
    int index = data->FindJoint(name);
    if (index >= 0)
        mask.SetBone(index, true);
    return *this;
}

Skeleton::Partition Skeleton::Partition::operator~() const {
    Partition result(*this);
    result.mask = ~result.mask;
    return result;
}

int Skeleton::Partition::operator==(const Partition &other) const { return mask == other.mask; }

const Skeleton::Partition *Skeleton::Partition::GetCurrent() { return currentPartition; }

void Skeleton::Partition::SetCurrent(const Partition *partition) {
    currentPartition = partition;
}

void Skeleton::Partition::SetMask(const EAGLAnim::BoneMask &value) { mask = value; }

const EAGLAnim::BoneMask *Skeleton::Partition::GetMask() const { return &mask; }

Skeleton::Skeleton() {
    matrices = 0;
    boneCount = 0;
}

Skeleton::~Skeleton() { FreeMatrices(matrices); }

} // namespace Character
} // namespace EALA
