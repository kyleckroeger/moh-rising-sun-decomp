// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDraw.h"

namespace EAGL {
void DrawArray::SetUpGeoPrim(int batch) {
    static int Elem_This[4];
    int start = batch * step;
    Elem_This[0] = count - start;
    if (Elem_This[0] > batchLimit)
        Elem_This[0] = batchLimit;
    EAGLInternal::ParameterSlot* slots = geoPrim->parameters;
    for (int i = 0; i < parameterCount; i++) {
        if (variables[i].stride) {
            slots[i].value = (unsigned char*)variables[i].value + start * variables[i].stride;
            if (variables[i].count == -1)
                slots[i].elementCount = Elem_This[0];
            else
                slots[i].elementCount = variables[i].count;
        }
    }
    if (parameter != -1) {
        slots[parameter].value = Elem_This;
        slots[parameter].elementCount = 1;
    }
}
} // namespace EAGL
