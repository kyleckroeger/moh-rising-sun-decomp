#ifndef GAME_EAGL_DRAW_INLINE_H
#define GAME_EAGL_DRAW_INLINE_H
#pragma interface
#include "EAGLDraw.h"

// Inline bodies are also emitted together in singledraw.cpp at 0x801e8224.
namespace EAGL {
inline bool DrawArray::Draw(int vertices) {
    bool result = false;
    if (!editing) {
        count = vertices;
        batches = (vertices - overlap - 1) / step + 1;
        if (*(int*)displayList == -1 || displayList[0] == (unsigned char)primitive) {
            gpDisplayList = displayList;
            gDisplayListSize = 260;
        }
        for (int i = 0; i < batches; i++) {
            SetUpGeoPrim(i);
            model->Draw();
        }
        gpDisplayList = 0;
        gDisplayListSize = 0;
        result = true;
    }
    return result;
}

inline bool DrawArray::SetLocalMatrix(const MATRIX4& matrix) {
    model->SetModelMatrix(matrix);
    return true;
}

inline void DrawGouraud::InternalFlush() {
    if (count) {
        array.Draw(count);
        count = 0;
    }
}

inline GeoPrimState* DrawGouraud::GetState() {
    return &state;
}

inline void DrawTextured::InternalFlush() {
    if (count) {
        array.Draw(count);
        count = 0;
    }
}

inline GeoPrimState* DrawTextured::GetState() {
    return &state;
}

inline void DrawTextured::SetModelMatrix(const MATRIX4& matrix) {
    array.SetLocalMatrix(matrix);
}

} // namespace EAGL
#endif
