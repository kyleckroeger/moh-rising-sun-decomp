// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotEdgeGeometry.h"

void CAreaEdge::GetEdgeVector(CVector3 &out) {
    CVector3 a, b;
    Point(a, vertex0);
    Point(b, vertex1);
    Subtract(out, b, a);
}

void CAreaEdge::GetMidPoint(CVector3 &out) {
    CVector3 a, b, delta;
    Point(a, vertex0);
    Point(b, vertex1);
    Subtract(delta, b, a);
    delta *= 0.5f;
    Add(out, a, delta);
}
