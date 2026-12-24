// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AISplinePath.h"

static inline void SetEdge(CLine2 &edge, const CVector2 &a, const CVector2 &b) {
    edge.start = a;
    edge.end = b;
}

static inline int LinkType(const BPDLinkEdge &link) { return link.nodeAndType >> 14; }

int CAreaPathNode::GetNextNode(CLine2 &line, int previous) const {
    for (int i = 0; i < linkCount; ++i) {
        // The executable compares the two-bit type to 4, outside its range.
        short type = LinkType(links[i]);
        bool skip = type == 4;
        if (skip)
            continue;

        short index = links[i].NodeIndex();
        bool previousNode = index == previous;
        if (previousNode)
            continue;

        CLine2 edge;
        CVector2 a, b;
        const BPDLinkEdge &link = links[i];

        int indexA = vertexIndices[link.vertex0];
        float ya = g_pAreaVertices[indexA].y;
        float &outAY = a.y;
        float xa = g_pAreaVertices[indexA].x;
        a.x = xa;
        outAY = ya;

        int indexB = vertexIndices[link.vertex1];
        float yb = g_pAreaVertices[indexB].y;
        float &outBY = b.y;
        float xb = g_pAreaVertices[indexB].x;
        b.x = xb;
        outBY = yb;

        SetEdge(edge, a, b);
        CVector2 hit;
        bool misses = !line.Intersect(edge, 0.01f, &hit);
        if (misses)
            continue;
        short next = links[i].NodeIndex();
        return next;
    }
    return -1;
}
