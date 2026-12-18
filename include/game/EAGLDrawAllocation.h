#ifndef GAME_EAGL_DRAW_ALLOCATION_H
#define GAME_EAGL_DRAW_ALLOCATION_H
#pragma interface
#include "EAGLDraw.h"

namespace EAGL {
inline DrawArray::DrawArray() : primitive(PRIMITIVE_POINT_LIST), geoPrim(0), variables(0),
    parameterCount(0), batches(0), editing(0), count(0), batchLimit(0), step(0),
    unknown_28(0), parameter(-1), overlap(0) {
    model = new DynamicModel;
    displayList = (unsigned char*)EAGLInternal::EAGLMalloc(260, 0);
    *(int*)displayList = -1;
}

inline DrawArray::~DrawArray() {
    if (variables) {
        unsigned int* allocation = (unsigned int*)variables - 1;
        EAGLInternal::EAGLFree(allocation, *allocation + 4);
    }
    delete model;
    EAGLInternal::EAGLFree(displayList, 260);
}
} // namespace EAGL
#endif
