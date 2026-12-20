// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

extern "C" unsigned char shapetypetobpp[128];

int SHAPE_depth(const SHAPE *shape) {
    return shapetypetobpp[*(const unsigned char *)shape & 127];
}
