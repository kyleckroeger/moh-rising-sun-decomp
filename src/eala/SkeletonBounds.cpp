// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "EAGLAnim/Skeleton.h"
#include "CharacterTasks.h"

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
