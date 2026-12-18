// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "EAGLAnim/Skeleton.h"
#include "EAGLAnim/RawPoseMath.h"

#if defined(DECOMP_COMPARE)
namespace EALA {
namespace Character {

void LinearBlend::PerformBlend(float weight, float time, float *pose) {
    EAGLAnim::Skeleton *skeleton = Choreographer::Current()->GetClient()->GetSkeleton()->GetAnimSkeleton();
    for (unsigned int i = 0; i < count; ++i) {
        if (i != lowIndex && i != highIndex)
            tasks[i].task->Evaluate(time, 0);
    }
    // The target uses the incoming value directly as the weight.
    PoseBuffer buffer;
    tasks[lowIndex].task->Evaluate(time, pose);
    tasks[highIndex].task->Evaluate(time, buffer.pose);
    const EAGLAnim::BoneMask *mask = Choreographer::Current()->GetBoneMask();
    for (int i = skeleton->GetNumBones() - 1; i >= 0; --i) {
        if (mask && !mask->GetBone(i))
            continue;
        int index = i * 12 + 4;
        // Quaternion and translation use opposite input orders here.
        EAGLAnim::FastQuatBlendF4(weight, pose + index, buffer.pose + index, pose + index);
        index += 4;
        float *out = pose + index;
        float *in = buffer.pose + index;
        out[0] = weight * (out[0] - in[0]) + in[0];
        out[1] = weight * (out[1] - in[1]) + in[1];
        out[2] = weight * (out[2] - in[2]) + in[2];
    }
}

} // namespace Character
} // namespace EALA
#endif
