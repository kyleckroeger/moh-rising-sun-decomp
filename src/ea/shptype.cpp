// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

int SHAPE_type(int depth) {
    int type = 0;
    switch (depth) {
        case 4: type = 24; break;
        case 8: type = 25; break;
        case 16: case 565: type = 20; break;
        case 15: case 555: case 1555: case 3555: type = 21; break;
        case 32: case 8888: type = 22; break;
    }
    return type;
}
