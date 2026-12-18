// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"

#if defined(DECOMP_COMPARE)
CBotArea *GetBotArea(CAreaPathNode *);

void CalculateOpenRatio(CAreaPathNode *area) {
    int count = area->linkCount + area->borderVertexCount;
    float open = 0.0f;
    float closed = 0.0f;
    for (unsigned char i = 0; i < count; ++i) {
        const PropVec3 &v0 = g_pAreaVertices[area->vertexIndices[i]];
        const PropVec3 &v1 = g_pAreaVertices[area->vertexIndices[(i + 1) % count]];
        CVector3 a, b;
        a.Set(v0.x, v0.y, v0.z);
        b.Set(v1.x, v1.y, v1.z);
        float length = a.DistanceXY(b);
        if (area->IsEdgeConnected(i))
            open += length;
        else
            closed += length;
    }
    float fraction = open / (open + closed);
    GetBotArea(area)->openRatio = fraction;
}
#endif
