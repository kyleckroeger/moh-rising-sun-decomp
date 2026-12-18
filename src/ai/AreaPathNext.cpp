// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AISplinePath.h"

#if defined(DECOMP_COMPARE)
static inline void SetEdge(CLine2 &edge, const CVector2 &a, const CVector2 &b) {
    edge.start = a;
    edge.end = b;
}

static inline int LinkType(const BPDLinkEdge &link) { return link.nodeAndType >> 14; }

int CAreaPathNode::GetNextNode(CLine2 &line, int previous) const {
    for (int i = 0; i < linkCount; ++i) {
        // The executable compares the two-bit type to 4, outside its range.
        if (LinkType(links[i]) == 4 || links[i].NodeIndex() == previous)
            continue;
        CLine2 edge;
        CVector2 a, b;
        a.Set(g_pAreaVertices[vertexIndices[links[i].vertex0]].x, g_pAreaVertices[vertexIndices[links[i].vertex0]].y);
        b.Set(g_pAreaVertices[vertexIndices[links[i].vertex1]].x, g_pAreaVertices[vertexIndices[links[i].vertex1]].y);
        SetEdge(edge, a, b);
        CVector2 hit;
        if (line.Intersect(edge, 0.01f, &hit))
            return links[i].NodeIndex();
    }
    return -1;
}
#endif
