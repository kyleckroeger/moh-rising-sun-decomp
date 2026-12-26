#ifndef GAME_EAGL_DRAW_OBJECT_H
#define GAME_EAGL_DRAW_OBJECT_H
#include "EAGLDynamicLoader.h"
#include "EAGLDraw.h"

extern EAGL::RenderMethod rm_SingleDrawGouraud;
extern EAGL::RenderMethod rm_SingleDrawTexture;

inline GeoPrim_SingleDrawGouraud::GeoPrim_SingleDrawGouraud() {
    method = &rm_SingleDrawGouraud;
    pcode = 0;
    bool found;
    modelViewMatrix.value = EAGL::DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
    modelViewMatrix.elementCount = 1;
}

inline GeoPrim_SingleDrawTexture::GeoPrim_SingleDrawTexture() {
    method = &rm_SingleDrawTexture;
    pcode = 0;
    bool found;
    modelViewMatrix.value = EAGL::DynamicLoader::GetRegisteredVar("EAGL::ViewPort::gpModelViewMatrix", found);
    modelViewMatrix.elementCount = 1;
}
#endif
