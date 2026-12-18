// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"

int FindAdjacentEdge(int vertex, int excluded, CVector3 &start, CVector3 &end) {
    for (int i = 0; i < g_iNumPathFindingAreas; ++i) {
        CAreaPathNode *area = AIPathFinding::GetPathNodeByIndex(i);
        int count = area->linkCount + area->borderVertexCount;
        for (unsigned char j = 0; j < count; ++j) {
            if (area->IsEdgeConnected(j))
                continue;
            int a = area->vertexIndices[j];
            int b = area->vertexIndices[(j + 1) % count];
            if ((a == vertex && b != excluded) || (b == vertex && a != excluded)) {
                int old = a;
                if (b == vertex) {
                    a = b;
                    b = old;
                }
                start.Set(g_pAreaVertices[a].x, g_pAreaVertices[a].y, g_pAreaVertices[a].z);
                end.Set(g_pAreaVertices[b].x, g_pAreaVertices[b].y, g_pAreaVertices[b].z);
                // Return the original first index even if the endpoints were swapped.
                return old;
            }
        }
    }
    return -1;
}
