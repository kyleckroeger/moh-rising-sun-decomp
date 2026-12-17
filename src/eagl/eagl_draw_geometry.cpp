// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDraw.h"

namespace EAGL {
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
