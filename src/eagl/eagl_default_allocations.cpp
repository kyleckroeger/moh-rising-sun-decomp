// AI-assisted GR8E69 reconstruction. See docs/research/eagl-frame-setup.md.
#include "EAGLMemory.h"
extern "C" void *MEM_allocz(const char *, int, int);
extern "C" int MEM_free(void *);

namespace EAGLInternal {
static void *DefaultMalloc(unsigned int size, const char *name) {
    return MEM_allocz(name, size, 0);
}

static void DefaultFree(void *p, unsigned int) {
    MEM_free(p);
}

void *(*EAGLMalloc)(unsigned int, const char *) = DefaultMalloc;
void (*EAGLFree)(void *, unsigned int) = DefaultFree;
} // namespace EAGLInternal
