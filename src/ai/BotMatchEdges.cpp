// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"

#if defined(DECOMP_COMPARE)
float GetHeightDiff(CVector3 &, CVector3 &, CVector3 &, CVector3 &);
void SetJumpConnections2(float, CAreaPathNode *, CAreaPathNode *, int);

static inline void Vertex(CVector3 &point, int index) {
    point.Set(g_pAreaVertices[index].x, g_pAreaVertices[index].y, g_pAreaVertices[index].z);
}

void FindMatchingXYEdge(CAreaPathNode *area, int edge) {
    static float MAX_DIFF = 0.0001f;
    int count = area->linkCount + area->borderVertexCount;
    int v0 = area->vertexIndices[edge];
    int v1 = area->vertexIndices[(edge + 1) % count];
    CVector3 a, b;
    Vertex(a, v0);
    Vertex(b, v1);
    for (int i = 0; i < g_iNumPathFindingAreas; ++i) {
        CAreaPathNode *other = AIPathFinding::GetPathNodeByIndex(i);
        if (other == area)
            continue;
        int n = other->linkCount + other->borderVertexCount;
        for (unsigned char j = 0; j < n; ++j) {
            int v2 = other->vertexIndices[j];
            int v3 = other->vertexIndices[(j + 1) % n];
            if (v2 == v0 || v3 == v0 || v2 == v1 || v3 == v1)
                continue;
            CVector3 c, d;
            Vertex(c, v2);
            Vertex(d, v3);
            float ax = __builtin_fabsf(c.x - a.x);
            float ay = __builtin_fabsf(c.y - a.y);
            float bx = __builtin_fabsf(d.x - b.x);
            float by = __builtin_fabsf(d.y - b.y);
            float cx = __builtin_fabsf(c.x - b.x);
            float cy = __builtin_fabsf(c.y - b.y);
            float dx = __builtin_fabsf(d.x - a.x);
            float dy = __builtin_fabsf(d.y - a.y);
            if ((!(ax >= MAX_DIFF) && !(ay >= MAX_DIFF) && !(bx >= MAX_DIFF) && by < MAX_DIFF) ||
                (!(cx >= MAX_DIFF) && !(cy >= MAX_DIFF) && !(dx >= MAX_DIFF) && !(dy >= MAX_DIFF))) {
                float height = GetHeightDiff(a, b, c, d);
                SetJumpConnections2(height, area, other, edge);
            }
        }
    }
}
#endif
