// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"

CAreaEdge *GetAreaEdge(int);
void SetupAreaEdge(CAreaPathNode *, int, int);
void CalcCheckEdges(CAreaEdge *);
void CalculateOpenRatio(CAreaPathNode *);

void InitAreaEdges() {
    for (int i = 0; i < g_iNumAreaVertices; ++i) {
        CAreaEdge *edge = GetAreaEdge(i);
        edge->coverPoints = -1;
        edge->adjacent[1] = 0;
        edge->adjacent[0] = 0;
        edge->coverData = 0;
    }
    for (int i = 0; i < g_iNumPathFindingAreas; ++i) {
        CAreaPathNode *area = AIPathFinding::GetPathNodeByIndex(i);
        CalculateOpenRatio(area);
        int count = area->linkCount + area->borderVertexCount;
        for (unsigned char j = 0; j < count; ++j) {
            if (!area->IsEdgeConnected(j))
                SetupAreaEdge(area, area->vertexIndices[j], area->vertexIndices[(j + 1) % count]);
        }
    }
    for (int i = 0; i < g_iNumAreaVertices; ++i) {
        CAreaEdge *edge = GetAreaEdge(i);
        if (edge && edge->coverData)
            CalcCheckEdges(edge);
    }
}
