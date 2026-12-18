// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FESlotNode.h"

FESlotNode::~FESlotNode() {
    if (blocks)
        delete[] blocks;
}
