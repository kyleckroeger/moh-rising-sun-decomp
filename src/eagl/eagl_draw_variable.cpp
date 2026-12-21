// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDraw.h"

namespace EAGL {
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
            slot->elementCount = 1;
        } else {
            variables[index].count = length;
        }
        result = true;
    }
    return result;
}
} // namespace EAGL
