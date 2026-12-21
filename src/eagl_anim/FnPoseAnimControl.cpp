// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#include "EAGLAnim/FnPoseAnim.h"

namespace EAGLAnim {
unsigned short FnPoseAnim::GetTargetCheckSum() const { return mpAnim->GetTargetCheckSum(); }

FnPoseAnim::FnPoseAnim() {
    mType = AnimTypeId::ANIM_POSEANIM;
    mPrevKey = 0;
}

void FnPoseAnim::SetAnimMemoryMap(AnimMemoryMap *anim) { mpAnim = anim; }

bool FnPoseAnim::GetLength(float &timeLength) const {
    // GR8E69 returns a converted integer zero without consulting the map.
    int frames = 0;
    timeLength = frames;
    return true;
}
} // namespace EAGLAnim
