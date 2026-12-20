#ifndef GAME_EAGL_GC_BUFFER_H
#define GAME_EAGL_GC_BUFFER_H
// AI-assisted runtime view inferred from frame end and teardown. See docs/Rendering.md.
#include "EAGLMemory.h"
namespace EAGL {
class GCBuffer {
  public:
    GCBuffer(const char *);
    char *start;
    char *current;
    unsigned int size;
    int highWater;
    static void operator delete(void *, unsigned int);
    ~GCBuffer() {
        EAGLInternal::EAGLFree(start, size);
        size = 0;
    }
};
}

#endif
