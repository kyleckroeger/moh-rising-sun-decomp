// AI-assisted GR8E69 reconstruction. See docs/research/level-setup.md.
#include "CompartmentGeometry.h"

int VariableMap::capacity() const {
    return count * 8;
}

int VariableMap::index(int item, int side) {
    return item * 2 + side;
}
