// AI-assisted reconstruction from GR8E69. See docs/Rendering.md.
#include "EAGLDrawInit.h"

namespace EAGL {
static const char coordLabel[28] __attribute__((section(".rodata.coords"))) = "EAGL::SingleDraw Coord  Buf";
static const struct {
    char label[28], name[4];
} uv __attribute__((section(".rodata.uv"))) = {"EAGL::SingleDraw UV     Buf", "UV"};
static const struct {
    char name[8];
} texture __attribute__((section(".rodata.texture"))) = {"Texture"};

bool DrawTextured::Init() {
    positions = (COORD3*)AllocateDrawBuffer(192 * sizeof(COORD3), coordLabel);
    colours = (Colour*)AllocateDrawBuffer(192 * sizeof(Colour), colourLabel);
    texcoords = (COORD2*)AllocateDrawBuffer(192 * sizeof(COORD2), uv.label);
    state.SetPrimitiveType(primitive);
    array.SetGeoPrim(&geo);
    SetArrayPrimitive(array, primitive);
    array.SetParamName(fields.parameters);
    array.SetVar(fields.positions, positions, sizeof(COORD3), -1);
    array.SetVar(fields.colours, colours, sizeof(Colour), -1);
    array.SetVar(uv.name, texcoords, sizeof(COORD2), -1);
    array.SetVar(texture.name, 0, 0, -1);
    array.SetVar(fields.parameters, parameterData, 0, -1);
    array.SetVar(fields.state, &state, 0, -1);
    array.SetVar(fields.matrix, ViewPort::gpModelViewProjectionMatrix, 0, -1);
    count = 0;
    return true;
}
} // namespace EAGL
