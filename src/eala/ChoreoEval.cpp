// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include <string.h>
#include "EAGLAnim/RawPoseMath.h"
#include "ChoreoContext.h"

namespace EALA {
namespace Character {

// EAGLAnim::FastQuatBlendF4 with the sign test this unit compiles; the separate copy is inferred.
static inline void BlendRotation(float w, const float *d0, const float *d1, float *out) {
    float dot = d0[0] * d1[0] + d0[1] * d1[1] + d0[2] * d1[2] + d0[3] * d1[3];
    if (!(dot <= 0.0f)) {
        out[0] = w * (d1[0] - d0[0]) + d0[0];
        out[1] = w * (d1[1] - d0[1]) + d0[1];
        out[2] = w * (d1[2] - d0[2]) + d0[2];
        out[3] = w * (d1[3] - d0[3]) + d0[3];
    } else {
        out[0] = d0[0] - w * (d1[0] + d0[0]);
        out[1] = d0[1] - w * (d1[1] + d0[1]);
        out[2] = d0[2] - w * (d1[2] + d0[2]);
        out[3] = d0[3] - w * (d1[3] + d0[3]);
    }

    float s = 1.0f / sqrtf(out[0] * out[0] + out[1] * out[1] + out[2] * out[2] + out[3] * out[3]);

    out[0] *= s;
    out[1] *= s;
    out[2] *= s;
    out[3] *= s;
}

static inline void BlendTranslation(float weight, const float *from, float *output) {
    output[0] = weight * (output[0] - from[0]) + from[0];
    output[1] = weight * (output[1] - from[1]) + from[1];
    output[2] = weight * (output[2] - from[2]) + from[2];
}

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
                    int size = 12 * sizeof(float); // One packed pose record.
                    memcpy(previous[count], (char *)PoseBuffer::Output() + count * size, size);
                    ++count;
                }
            }
        }
        evaluated = true;
        Skeleton::Partition::SetCurrent(partition);
        current = it->second.iterator;
        it->second.iterator->Evaluate(time, PoseBuffer::Output());
        current = Resource::Pointer<StateIterator>();

        if (blend) {
            float weight = 1.0f - it->second.weight;
            for (unsigned int i = 0; i < count; ++i) {
                // The target writes contiguous output records, even for a sparse mask.
                float *output = PoseBuffer::Output() + 12 * i;
                BlendRotation(weight, &previous[i][4], &output[4], &output[4]);
                BlendTranslation(weight, &previous[i][8], &output[8]);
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
