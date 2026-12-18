// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"
#include "AIBot.h"
#include "SceneNode.h"
#include "AIFloodSearch.h"

CAreaEdge *GetCoverEdge(int, int);

int FindThreatPoints2(int areaIndex, float radius, CBotObject *bot) {
    g_FSearch.BeginSearch(areaIndex, radius);
    bot->threatCount = 0;
    CVector3 position;
    ((ISceneNode *)bot)->GetPosition(position);
    // Seed the first slot without incrementing the count.
    bot->threatPositions[bot->threatCount] = bot->enemyInView->position;
    short index;
    while (g_FSearch.GetNextArea(index)) {
        CAreaPathNode *area = AIPathFinding::GetPathNodeByIndex(index);
        int count = area->linkCount + area->borderVertexCount;
        for (int i = 0; i < count; ++i) {
            CAreaEdge *edge = GetCoverEdge(area->vertexIndices[i], area->vertexIndices[(i + 1) % count]);
            if (edge && edge->GetThreatPositions(bot) && bot->threatCount >= 5)
                return 1;
        }
    }
    return bot->threatCount > 0;
}
