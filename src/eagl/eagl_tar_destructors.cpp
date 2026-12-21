// AI-assisted GR8E69 reconstruction. See docs/Rendering.md.
#include "TARExtension.h"

namespace EAGLInternal {
struct RuntimeTAR {
    EAGL::TAR tar;
    unsigned char unknown58[8];
};

void RuntimeAllocTARDestructor(void *data, int count) {
    RuntimeTAR *items = (RuntimeTAR *)data;
    for (int i = 0; i < count; ++i)
        items[i].tar.~TAR();
    EAGLFree(data, sizeof(RuntimeTAR) * count);
}

void TARDestructor(void *data) {
    ((EAGL::TAR *)data)->~TAR();
}
} // namespace EAGLInternal
