// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#include "EAGLAnim/PoseAdapters.h"
namespace EAGLAnim {
void FnGraft::operator delete(void *p, unsigned int bytes) {
    EAGLInternal::EAGLFree(p, bytes);
}
void FnPoseMirror::operator delete(void *p, unsigned int bytes) {
    EAGLInternal::EAGLFree(p, bytes);
}
} // namespace EAGLAnim
