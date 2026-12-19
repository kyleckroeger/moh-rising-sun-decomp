// AI-assisted reconstruction from GR8E69. Frontline references and changes in docs/research/frontline-schedules.md.
#include "Font.h"

CColor CFont::GetColor() {
    unsigned int packed = handle->color;
    CColor color;
    color.r = 0;
    color.g = 0;
    color.b = 0;
    color.a = 255;
    color.r = packed >> 24;
    color.g = packed >> 16;
    color.b = packed >> 8;
    color.a = packed;
    return color;
}
