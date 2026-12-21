// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#include "EAGLAnim/FnPoseAnim.h"

namespace EAGLAnim {
void PoseAnim::InitAnimMemoryMap(AnimMemoryMap *anim) {
    FnPoseAnim temp;
    // Only the vtable pointer is patched in the reserved prefix of the map.
    unsigned int *prefix = reinterpret_cast<unsigned int *>(anim) - 4;
    *prefix = *reinterpret_cast<unsigned int *>(&temp);
}
} // namespace EAGLAnim
