// AI-assisted reconstruction of source/Character/Skeleton.cpp; see docs/Animation.md.
#define CHARACTER_SKELETON_COPY
#include "profile.h"
#include <map>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "EAGLAnim/Skeleton.h"
#include "CharacterTasks.h"
#include "CharacterSkeleton.h"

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

using namespace EALA::Character;
int Skeleton::GetJointIndex(TYPE_JOINT type) const {
    if (type == TYPE_JOINT_0)
        return 0;
    if (type == TYPE_JOINT_1)
        return 1;
    return -1;
}

namespace EALA {
namespace Character {

void Skeleton::Bind(Resource::Pointer<SkeletonData> resource) {
    data = resource;
    FreeMatrices(matrices);
    int count = resource->skeleton->GetNumBones();
    boneCount = count;
    unsigned int *header = (unsigned int *)EAGLInternal::EAGLMalloc(count * sizeof(*matrices) + 8, 0);
    EAGL::Transform *array = (EAGL::Transform *)(header + 2);
    ((unsigned int *)array)[-2] = count;
    matrices = array;
    SetStillPose(0);
    wholeBody.Initialize(this, 0, false);
    wholeBody.SetMask(data->mask);
}

EAGL::Transform *Skeleton::FindAttachPoint(const char *name) {
    if (!data)
        return 0;
    int index = data->FindAttachPoint(name);
    if (index < 0) {
        index = data->FindJoint(name);
        if (index < 0)
            return 0;
    }
    return matrices + index;
}

} // namespace Character
} // namespace EALA

using namespace EALA::Character;
int Skeleton::FindJoint(const char *name) const {
    if (HasData())
        return data->FindJoint(name);
    return -1;
}
int Skeleton::FindJoint(unsigned int crc) const {
    if (HasData())
        return data->FindJoint(crc);
    return -1;
}
bool Skeleton::IsJointBvExcluded(int joint) const {
    if (HasData())
        return data->IsJointBvExcluded(joint);
    return false;
}
void Skeleton::PrepForSkinning() {
    if (data)
        data->PrepForSkinning(matrices);
}

namespace EALA {
namespace Character {

// Unordered comparisons retain the lower bound and select the incoming upper value.
static inline const float &Lower(const float &bound, const float &value) {
    if (!(bound >= value))
        return bound;
    return value;
}

static inline const float &Upper(const float &bound, const float &value) {
    if (!(bound >= value))
        return value;
    return bound;
}

void Skeleton::GetBoundingVolume(COORD3 &low, COORD3 &high) const {
    low.x = matrices[0].m[3][0];
    low.y = matrices[0].m[3][1];
    low.z = matrices[0].m[3][2];
    high = low;
    for (unsigned int i = 1; i < boneCount; ++i) {
        if (!IsJointBvExcluded(i)) {
            low.x = Lower(low.x, matrices[i].m[3][0]);
            low.y = Lower(low.y, matrices[i].m[3][1]);
            low.z = Lower(low.z, matrices[i].m[3][2]);
            high.x = Upper(high.x, matrices[i].m[3][0]);
            high.y = Upper(high.y, matrices[i].m[3][1]);
            high.z = Upper(high.z, matrices[i].m[3][2]);
        }
    }
    low.x -= 0.1f;
    low.y -= 0.1f;
    low.z -= 0.1f;
    high.x += 0.1f;
    high.y += 0.1f;
    high.z += 0.1f;
}

void Skeleton::SetStillPose(const Partition *partition) {
    EAGLAnim::BoneMask *mask = 0;
    if (partition)
        mask = (EAGLAnim::BoneMask *)partition->GetMask();
    if (data) {
        PoseBuffer buffer;
        EAGLAnim::Skeleton *skeleton = data->skeleton;
        skeleton->GetStillPose(buffer.pose, mask);
        skeleton->PoseSQTToLocal(buffer.pose, matrices, mask);
        skeleton->PoseLocalToGlobal(matrices, matrices, mask);
    }
}

} // namespace Character
} // namespace EALA

using namespace EALA::Character;
void Skeleton::GetStillPose(float *pose) {
    data->skeleton->GetStillPose(pose, 0);
}
void Skeleton::StorePose(float *pose) {
    if (HasData() && data->skeleton)
        data->skeleton->PoseSQTToGlobal(pose, matrices, 0);
}
