// AI-assisted reconstruction from GR8E69. See docs/Frontend.md.
#include "FEFieldNode.h"

FEFieldNode::~FEFieldNode() {
    if (value)
        delete[] value;
}
