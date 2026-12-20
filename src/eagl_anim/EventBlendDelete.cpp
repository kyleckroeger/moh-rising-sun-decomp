// AI-assisted GR8E69 reconstruction. See docs/Animation.md and NOTICE.
#pragma implementation "EventBlend.h"
#include "EAGLAnim/EventBlend.h"
namespace EAGLAnim {
FnEventBlender::~FnEventBlender() {}
void FnEventBlender::operator delete(void *p, unsigned int bytes) {
    EAGLInternal::EAGLFree(p, bytes);
}
} // namespace EAGLAnim
