// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include <string.h>
#include "EAGLAnim/RawPoseMath.h"
#include "ChoreoContext.h"

#if defined(DECOMP_COMPARE)
namespace EALA {
namespace Character {

void Choreographer::EvalPose(float time) {
    ChoreoContext context(this);
    bool evaluated = false;
    ContextMap::iterator it = contexts.begin();
    ContextMap::iterator end = contexts.end();
    for (; it != end; ++it) {
        const Skeleton::Partition *partition = it->first;
        if (!partition)
            partition = &GetClient()->GetSkeleton()->wholeBody;

        const float rate = 8.0f;
        if (it->second.enabled && !(it->second.weight >= 1.0f))
            it->second.weight += time * rate;
        if (!it->second.enabled && !(it->second.weight <= 0.0f))
            it->second.weight -= time * rate;
        if (!(it->second.weight <= 1.0f))
            it->second.weight = 1.0f;
        if (!(it->second.weight >= 0.0f))
            it->second.weight = 0.0f;
        if (it->second.weight == 0.0f)
            continue;

        bool blend = it->second.weight < 1.0f;
        unsigned int count = 0;
        int indices[70];
        float previous[70][12];
        if (blend) {
            unsigned int bones = GetClient()->GetSkeleton()->boneCount;
            const EAGLAnim::BoneMask *mask = partition->GetMask();
            for (int i = 0; i < bones; ++i) {
                if (mask->GetBone(i)) {
                    // The index is saved, but both copies use the packed record number.
                    indices[count] = i;
                    memcpy(previous[count], PoseBuffer::Output() + count * 12, 48);
                    ++count;
                }
            }
        }
        evaluated = true;
        Skeleton::Partition::SetCurrent(partition);
        current = it->second.iterator;
        it->second.iterator->Evaluate(time, PoseBuffer::Output());
        current = 0;

        if (blend) {
            float weight = 1.0f - it->second.weight;
            for (unsigned int i = 0; i < count; ++i) {
                // The target writes contiguous output records, even for a sparse mask.
                float *output = PoseBuffer::Output() + 12 * i;
                EAGLAnim::FastQuatBlendF4(weight, previous[i] + 4, output + 4, output + 4);
                float *translation = output + 8;
                const float *from = previous[i] + 8;
                translation[0] = weight * (translation[0] - from[0]) + from[0];
                translation[1] = weight * (translation[1] - from[1]) + from[1];
                translation[2] = weight * (translation[2] - from[2]) + from[2];
            }
        }
    }

    Skeleton *skeleton = GetClient()->GetSkeleton();
    if (evaluated) {
        float *pose = PoseBuffer::Output();
        for (PoseModifier *modifier = poseModifiers; modifier; modifier = modifier->next)
            modifier->ModifyPose(time, pose);
        ApplyMotion();
        skeleton->StorePose(pose);
    }
    GetClient()->UpdateAnimCallback(time);
}

} // namespace Character
} // namespace EALA
#endif
