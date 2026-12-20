// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

int SHAPE_cluttype(int depth) {
    int type = 0;
    switch (depth) {
        case 15: type = 50; break;
        case 16: type = 49; break;
        case 18: case 24: break;
        case 32: type = 51; break;
    }
    return type;
}
