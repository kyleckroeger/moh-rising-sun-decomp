// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDraw.h"

namespace EAGL {
DrawArray::DrawArray() : primitive(PRIMITIVE_POINT_LIST), geoPrim(0), variables(0),
    parameterCount(0), batches(0), editing(0), count(0), batchLimit(0), step(0),
    unknown_28(0), parameter(-1), overlap(0) {
    model = new DynamicModel;
    displayList = (unsigned char*)EAGLInternal::EAGLMalloc(260, 0);
    *(int*)displayList = -1;
}

DrawArray::~DrawArray() {
    if (variables) {
        unsigned int* allocation = (unsigned int*)variables - 1;
        EAGLInternal::EAGLFree(allocation, *allocation + 4);
    }
    delete model;
    EAGLInternal::EAGLFree(displayList, 260);
}

bool DrawArray::SetGeoPrim(GeoPrim* geo) {
    bool result = false;
    geoPrim = geo;
    model->AddGeoPrim(geo);
    parameterCount = 0;
    while (geoPrim->method->fieldNames[parameterCount])
        parameterCount++;
    unsigned int bytes = parameterCount * sizeof(Variable);
    unsigned int* allocation = (unsigned int*)EAGLInternal::EAGLMalloc(bytes + 4, "mUserVarData");
    *allocation = bytes;
    variables = (Variable*)(allocation + 1);
    if (variables) {
        for (int i = 0; i < parameterCount; i++) {
            variables[i].value = 0;
            variables[i].stride = 0;
            variables[i].count = -1;
        }
        result = true;
    }
    return result;
}
} // namespace EAGL
