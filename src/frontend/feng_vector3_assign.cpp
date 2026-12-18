// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEngInterpolation.h"

FEVector3 &FEVector3::operator=(const FEVector3 &other) {
    x = other.x;
    y = other.y;
    z = other.z;
    return *this;
}
