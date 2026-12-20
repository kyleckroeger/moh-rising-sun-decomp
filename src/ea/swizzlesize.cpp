// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

int SHAPE_swizzlesize32(int width, int height) {
    return ((width + 3) >> 2) * ((height + 3) >> 2) * 64;
}

int SHAPE_swizzlesize16(int width, int height) {
    return ((width + 3) >> 2) * ((height + 3) >> 2) * 32;
}

int SHAPE_swizzlesize8(int width, int height) {
    return ((width + 7) >> 3) * ((height + 3) >> 2) * 32;
}

int SHAPE_swizzlesize4(int width, int height) {
    return ((width + 7) >> 3) * ((height + 7) >> 3) * 32;
}
