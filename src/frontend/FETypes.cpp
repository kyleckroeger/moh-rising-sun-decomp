// FEColor: four integer channels, clamped when packed into a 32-bit colour.
// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEColor.h"

FEColor::FEColor(unsigned long color) {
    a = color >> 24;
    r = (color >> 16) & 0xff;
    g = (color >> 8) & 0xff;
    b = color & 0xff;
}
FEColor::operator unsigned long() const {
    int red = r < 0 ? 0 : (r > 255 ? 255 : (unsigned char)r);
    int green = g < 0 ? 0 : (g > 255 ? 255 : (unsigned char)g);
    int blue = b < 0 ? 0 : (b > 255 ? 255 : (unsigned char)b);
    int alpha = a < 0 ? 0 : (a > 255 ? 255 : (unsigned char)a);
    return (alpha << 24) | (red << 16) | (green << 8) | blue;
}
FEColor &FEColor::operator=(const FEColor &color) {
    a = color.a;
    r = color.r;
    g = color.g;
    b = color.b;
    return *this;
}

FEColor FEColor::operator-(const FEColor &other) const {
    FEColor result;
    result.r = r - other.r;
    result.g = g - other.g;
    result.b = b - other.b;
    result.a = a - other.a;
    return result;
}
