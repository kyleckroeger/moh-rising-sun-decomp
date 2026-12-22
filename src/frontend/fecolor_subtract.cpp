// AI-assisted GR8E69 reconstruction; see docs/research/feng-packages.md.
#include "FEColor.h"
FEColor FEColor::operator-(const FEColor &other) const {
    FEColor result;
    result.r = r - other.r;
    result.g = g - other.g;
    result.b = b - other.b;
    result.a = a - other.a;
    return result;
}
