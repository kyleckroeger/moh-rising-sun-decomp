// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "Graph.h"

CGraph::CGraph() : count(0) {}

float CGraph::GetValue(float x) {
    if (!(x >= points[0].x))
        return points[0].y;
    for (unsigned int i = 1; i < count; ++i) {
        const SGraphPair &p0 = points[i - 1];
        const SGraphPair &p1 = points[i];
        if (x < p1.x)
            return p0.y + (p1.y - p0.y) * ((x - p0.x) / (p1.x - p0.x));
    }
    return points[count - 1].y;
}

void CGraph::Set(SGraphPair *values, unsigned int size) {
    count = size;
    points = values;
}
