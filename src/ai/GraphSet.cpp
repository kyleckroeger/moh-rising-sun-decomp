// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"

void CGraph::Set(SGraphPair *values, unsigned int size) {
    count = size;
    points = values;
}
