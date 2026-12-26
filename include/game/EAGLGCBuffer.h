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
    static void *operator new(unsigned int n) { return EAGLInternal::EAGLMalloc(n, 0); }
    static void operator delete(void *, unsigned int);
    ~GCBuffer() {
        EAGLInternal::EAGLFree(start, size);
        size = 0;
    }
#ifdef GAME_WHOLE_FILE
    // Inlined by RenderContext::SetupFrameBuffers; the name is inferred.
    int Allocate(unsigned int bytes) {
        if (start) {
            delete[] start;
            size = 0;
            current = 0;
            start = 0;
        }
        start = (char *)EAGLInternal::EAGLMalloc(bytes, "EAGL::GCBuffer::mbegin");
        current = start;
        if (!start) {
            size = 0;
            return 0;
        }
        size = bytes;
        return 1;
    }
#endif
};
#ifdef GAME_WHOLE_FILE
inline void GCBuffer::operator delete(void *p, unsigned int size) { EAGLInternal::EAGLFree(p, size); }
#endif
}

#endif
