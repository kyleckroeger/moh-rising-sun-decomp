#ifndef GAME_EAGL_DRAW_NAMES_H
#define GAME_EAGL_DRAW_NAMES_H
#pragma interface
#include "EAGLDraw.h"

namespace EAGL {
inline bool DrawArray::SetParamName(const char* name) {
    parameter = FindParameter(name);
    return parameter != -1;
}

inline bool DrawArray::SetVar(const char* name, void* value, int stride, int length) {
    return SetVar(FindParameter(name), value, stride, length);
}
} // namespace EAGL
#endif
