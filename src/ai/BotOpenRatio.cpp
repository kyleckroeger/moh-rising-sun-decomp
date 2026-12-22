// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"

CBotArea *GetBotArea(CAreaPathNode *);

void CalculateOpenRatio(CAreaPathNode *area) {
    int count = area->linkCount + area->borderVertexCount;
    float open = 0.0f;
    float closed = 0.0f;
    for (unsigned char i = 0; i < count; ++i) {
        int first = area->vertexIndices[i];
        int second = area->vertexIndices[(i + 1) % count];
        CVector3 a, b;
        a.Set(g_pAreaVertices[first].x, g_pAreaVertices[first].y, g_pAreaVertices[first].z);
        b.Set(g_pAreaVertices[second].x, g_pAreaVertices[second].y, g_pAreaVertices[second].z);
        float length = a.DistanceXY(b);
        if (area->IsEdgeConnected(i))
            open += length;
        else
            closed += length;
    }
    float fraction = open / (open + closed);
    GetBotArea(area)->openRatio = fraction;
}
