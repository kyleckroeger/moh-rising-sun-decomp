// AI-assisted GR8E69 reconstruction. See docs/Animation.md.
#include "profile.h"
#include "CharacterTasks.h"
#include "EAGLAnim/Skeleton.h"
#if defined(DECOMP_COMPARE)
namespace EALA {
namespace Character {

void Animation::GetRootTransform(float *pose, Skeleton *skeleton, float time, COORD3 &translation,
                                 COORD4 &rotation) {
    EAGLAnim::BoneMask mask(false);
    mask.SetAll(true);
    skeleton->GetAnimSkeleton()->GetStillPose(pose, &mask);
    EvalSQT(skeleton, time, pose, &mask);
    GetRootTransform(pose, skeleton, translation, rotation);
}

} // namespace Character
} // namespace EALA
#endif
