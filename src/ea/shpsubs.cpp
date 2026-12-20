// AI-assisted GR8E69 shape reconstruction. See docs/research/ea-shape.md.
#include "EAShape.h"

extern "C" char *SHAPE_name(void *base, int index, char *name) {
    int *directory = (int *)base;
    int key = 0;
    if (index < directory[2])
        key = directory[4 + 2 * index];
    *(int *)name = key;
    return name;
}
