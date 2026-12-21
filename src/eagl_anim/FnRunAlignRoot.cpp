// Reconstructed from the pinned GR8E69 target; reference names follow the CC0
// dbalatoni13/nfsmw EAGL4Anim headers. See docs/Animation.md.
#include "EAGLAnim/BlenderMath.h"
#include "EAGLAnim/FnRunBlender.h"
namespace EAGLAnim {
void FnRunBlender::AlignRootQ(float *sqt) const {
    COORD4 out;
    MultiplyQ(sqt + 4, &mAlignQ.x, &out.x);
    *reinterpret_cast<COORD4 *>(sqt + 4) = out;
}
} // namespace EAGLAnim
