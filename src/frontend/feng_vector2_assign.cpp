// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEngInterpolation.h"

FEVector2 &FEVector2::operator=(const FEVector2 &other) {
    x = other.x;
    y = other.y;
    return *this;
}
