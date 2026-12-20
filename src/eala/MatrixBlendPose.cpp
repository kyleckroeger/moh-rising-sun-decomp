// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "EAGLAnim/Skeleton.h"
#include "CharacterBlendMath.h"

namespace EALA {
namespace Character {
void MatrixBlend::PerformBlend(float w0, float w1, float w2, float time, float *pose) {
    EAGLAnim::Skeleton *skeleton = Choreographer::Current()->GetClient()->GetSkeleton()->GetAnimSkeleton();
    for (unsigned int i = 0; i < count; ++i) {
        if (i != first && i != second && i != third) {
            tasks[i].task->Evaluate(time, 0);
        }
    }
    float weight = w1 / (w0 + w1);
    PoseBuffer buffer;
    tasks[first].task->Evaluate(time, pose);
    tasks[second].task->Evaluate(time, buffer.pose);
    int i;
    const EAGLAnim::BoneMask *mask = Choreographer::Current()->GetBoneMask();
    for (i = skeleton->GetNumBones() - 1; i >= 0; --i) {
        if (mask && !mask->GetBone(i)) {
            continue;
        }
        int index = i * 12 + 4;
        BlendQuaternion(weight, pose + index, buffer.pose + index, pose + index);
    }
    tasks[third].task->Evaluate(time, buffer.pose);
    for (i = skeleton->GetNumBones() - 1; i >= 0; --i) {
        if (mask && !mask->GetBone(i)) {
            continue;
        }
        int index = i * 12 + 4;
        BlendQuaternion(w2, pose + index, buffer.pose + index, pose + index);
    }
}
} // namespace Character
} // namespace EALA
