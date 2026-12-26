// EAGL's linear buffer for display lists and volatile vertices. See docs/Rendering.md.
#include "EAGLGCBuffer.h"

EAGL::GCBuffer::GCBuffer(const char *) {
    start = 0;
    size = 0;
    highWater = 0;
    current = 0;
}
