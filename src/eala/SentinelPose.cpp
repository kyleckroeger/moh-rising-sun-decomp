// AI-assisted reconstruction from GR8E69. See docs/Animation.md.
#include "profile.h"
#include "EAGLAnim/Skeleton.h"
#include "CharacterTasks.h"

#if defined(DECOMP_COMPARE)
namespace EALA {
namespace Character {

void Sentinel::EvalPose(float, float *pose) {
    if (pose) {
        const EAGLAnim::BoneMask *mask = Choreographer::Current()->GetBoneMask();
        Choreographer::Current()->GetClient()->GetSkeleton()->GetAnimSkeleton()->GetStillPose(pose, mask);
    }
}

} // namespace Character
} // namespace EALA
#endif
