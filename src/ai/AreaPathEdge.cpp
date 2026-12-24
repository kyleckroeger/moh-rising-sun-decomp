// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AISplinePath.h"

bool CAreaPathNode::LineEndsAtLinkEdge(const CLine2 &line, CAreaPathNode *neighbor) const {
    float distanceSquared;
    for (int i = 0; i < linkCount; ++i) {
        if (AIPathFinding::GetPathNodeByIndex(links[i].NodeIndex()) != neighbor)
            continue;
        CVector2 a;
        a.Set(g_pAreaVertices[vertexIndices[links[i].vertex0]].x, g_pAreaVertices[vertexIndices[links[i].vertex0]].y);
        CVector2 delta = a;
        delta -= line.end;
        distanceSquared = delta.LengthSquared();
        if (distanceSquared < 0.000001f)
            return true;
        CVector2 b;
        b.Set(g_pAreaVertices[vertexIndices[links[i].vertex1]].x, g_pAreaVertices[vertexIndices[links[i].vertex1]].y);
        delta = b;
        delta -= line.end;
        distanceSquared = delta.LengthSquared();
        if (distanceSquared >= 0.000001f)
            break;
        return true;
    }
    return false;
}
