// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDraw.h"
extern "C" int strcmp(const char*, const char*);

namespace EAGL {
inline int DrawArray::FindParameter(const char* name) {
    int found = -1;
    for (int i = 0; i < parameterCount; ++i) {
        if (!strcmp(name, geoPrim->method->fieldNames[i])) {
            found = i;
            break;
        }
    }
    return found;
}

bool DrawArray::SetParamName(const char* name) {
    parameter = FindParameter(name);
    return parameter != -1;
}

bool DrawArray::SetVar(const char* name, void* value, int stride, int length) {
    return SetVar(FindParameter(name), value, stride, length);
}

bool DrawArray::SetVar(int index, void* value, int stride, int length) {
    bool result = false;
    if (index != -1) {
        if ((unsigned int)value & 3)
            PrintMessage(0, "DrawArray: User Var: %s is not aligned to %d-byte boundary!\n",
                         geoPrim->method->fieldNames[index], 4);
        variables[index].value = value;
        variables[index].stride = stride;
        EAGLInternal::ParameterSlot* slot = &geoPrim->parameters[index];
        if (!stride) {
            slot->value = variables[index].value;
            slot->unknown = 1;
        } else {
            variables[index].count = length;
        }
        result = true;
    }
    return result;
}
} // namespace EAGL
