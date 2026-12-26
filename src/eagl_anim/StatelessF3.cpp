// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#define FN_STATELESS_CALLED
#include "EAGLAnim/FnStatelessF3.h"
namespace EAGLAnim {
void StatelessF3::InitAnimMemoryMap(AnimMemoryMap *anim) {
    FnStatelessF3 temp;
    // The other words in this 24-byte prefix remain untouched.
    unsigned int *prefix = reinterpret_cast<unsigned int *>(anim) - 6;
    *prefix = *reinterpret_cast<unsigned int *>(&temp);
}
} // namespace EAGLAnim
