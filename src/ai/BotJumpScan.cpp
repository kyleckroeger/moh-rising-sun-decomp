// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"

void InitJumpPoints();
void FindMatchingXYEdge(CAreaPathNode *, int);
extern int nLinksAdded;

void FindJumpConnections2() {
    static int bFindJumpLinks = 0;
    InitJumpPoints();
    if (!bFindJumpLinks)
        return;
    for (int i = 0; i < g_iNumPathFindingAreas; ++i) {
        nLinksAdded = 0;
        CAreaPathNode *area = AIPathFinding::GetPathNodeByIndex(i);
        int count = area->linkCount + area->borderVertexCount;
        for (unsigned char j = 0; j < count; ++j) {
            if (!area->IsEdgeConnected(j))
                FindMatchingXYEdge(area, j);
        }
    }
}
