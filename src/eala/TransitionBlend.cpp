// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "EAGLAnim/Skeleton.h"
#include "CharacterBlendMath.h"

namespace EALA {
namespace Character {

void Transition::PerformBlend(float weight, float time, float *pose) {
    EAGLAnim::Skeleton *skeleton = Choreographer::Current()->GetClient()->GetSkeleton()->GetAnimSkeleton();
    from->Reparent(this);
    from->Evaluate(time, pose);
    PoseBuffer buffer;
    forwarding = 1;
    to->Evaluate(time, buffer.pose);
    forwarding = 0;
    const EAGLAnim::BoneMask *mask = Choreographer::Current()->GetBoneMask();
    for (int i = skeleton->GetNumBones() - 1; i >= 0; --i) {
        if (mask && !mask->GetBone(i)) {
            continue;
        }
        int rotation = i * 12 + 4;
        BlendQuaternion(weight, buffer.pose + rotation, pose + rotation, pose + rotation);
        int index = i * 12;
        int translation = index + 8;
        BlendTranslation(weight, buffer.pose + translation, pose + translation, pose + translation);
    }
}

} // namespace Character
} // namespace EALA
