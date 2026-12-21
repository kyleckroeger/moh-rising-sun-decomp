// AI-assisted GR8E69 reconstruction. See docs/research/animation-render-tails.md.
#include "EAGLGCBuffer.h"

void EAGL::GCBuffer::operator delete(void *p, unsigned int size) {
    EAGLInternal::EAGLFree(p, size);
}
