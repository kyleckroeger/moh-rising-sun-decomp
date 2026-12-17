#ifndef GAME_EAGL_DRAW_EDIT_H
#define GAME_EAGL_DRAW_EDIT_H
#include "EAGLDrawInline.h"
#include <dolphin/base/PPCArch.h>

namespace EAGL {
inline void DrawArray::BeginEdit() {
    RenderContextExtension::WaitForDrawsToComplete();
    editing = 1;
}

inline void DrawArray::EndEdit() {
    if (editing) {
        for (int i = 0; i < parameterCount; i++) {
            if (variables[i].stride && variables[i].count > 0) {
                DCStoreRangeNoSync(variables[i].value,
                    geoPrim->method->fieldSizes[i] * variables[i].count);
            }
        }
        GXInvalidateVtxCache();
        PPCSync();
    }
    editing = 0;
}

} // namespace EAGL
#endif
