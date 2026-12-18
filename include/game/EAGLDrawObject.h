#ifndef GAME_EAGL_DRAW_OBJECT_H
#define GAME_EAGL_DRAW_OBJECT_H
#include "EAGLDynamicLoader.h"
#include "EAGLDrawAllocation.h"

extern EAGL::RenderMethod rm_SingleDrawGouraud;
extern EAGL::RenderMethod rm_SingleDrawTexture;

namespace EAGL {
inline SingleDrawPrim::SingleDrawPrim(RenderMethod* render) {
    method = render;
    unknown_04 = 0;
    bool found;
    modelViewMatrix.value = DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
    modelViewMatrix.unknown = 1;
}

inline void FreeDrawBuffer(void* data) {
    if (data) {
        unsigned int* p = (unsigned int*)data - 1;
        EAGLInternal::EAGLFree(p, *p + 4);
    }
}
} // namespace EAGL
#endif
