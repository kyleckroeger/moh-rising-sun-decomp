// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#ifndef GAME_EAGL_DRAW_INIT_H
#define GAME_EAGL_DRAW_INIT_H
#include "EAGLDrawGeometry.h"
#include "EAGLDrawNames.h"
#include "EAGLDrawPrimitive.h"
#include "EAGLViewPort.h"

namespace EAGL {
// The two draw paths share the color allocation label and these aligned field names.
static const char colourLabel[28] __attribute__((section(".rodata.colour"))) = "EAGL::SingleDraw Colour Buf";
struct DrawFieldNames {
    char parameters[12], positions[12], colours[8], state[8], matrix[12];
};

static const DrawFieldNames fields __attribute__((section(".rodata.fields"))) = {
    "Parameters", "Coordinates", "Colours", "State", "MVMatrix"
};

inline void *AllocateDrawBuffer(unsigned int bytes, const char *label) {
    unsigned int *data = (unsigned int*)EAGLInternal::EAGLMalloc(bytes + 4, label);
    *data = bytes;
    return data + 1;
}
} // namespace EAGL
#endif
