// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

int SHAPE_isclut(int type) {
    int palette = 0;
    switch (type) {
        case 32: case 33: case 34: case 36:
        case 41: case 42: case 44: case 45: case 46:
        case 48: case 49: case 50: case 51: case 56:
            palette = 1;
            break;
    }
    return palette;
}
