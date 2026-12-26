// EAGL's default memory functions. See docs/research/eagl-frame-setup.md.
#include "EAGLMemory.h"
#include "EACore.h"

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
