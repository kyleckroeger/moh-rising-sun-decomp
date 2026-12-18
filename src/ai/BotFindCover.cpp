// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"
#include "AIBot.h"
#include "SceneNode.h"
#include "AIFloodSearch.h"

CAreaEdge *GetCoverEdge(int, int);

extern int s_nVisChecks;
extern sCoverData s_CoverData;
extern float s_BestScore;

static inline void Extend(CVector3 &point, const CVector3 &center, const CVector3 &end) {
    point.x = center.x + (end.x - center.x) * 1.5f;
    point.y = center.y + (end.y - center.y) * 1.5f;
    point.z = center.z + (end.z - center.z) * 1.5f;
}

int FindCover2(int areaIndex, const CVector3 &target, CBotObject *bot, sCoverData &cover) {
    CVector3 position;
    int found = 0;
    s_nVisChecks = 0;
    ((ISceneNode *)bot)->GetPosition(position);
    s_BestScore = 10000000.0f;
    s_CoverData.pathNode = -1;
    float minimum = bot->GetMinWeaponRange();
    float maximum = bot->GetMaxWeaponRange();
    int last = bot->cover.pathStep;
    g_FSearch.BeginSearch(areaIndex, 30.0f);
    short index;
    while (g_FSearch.GetNextArea(index)) {
        CAreaPathNode *area = AIPathFinding::GetPathNodeByIndex(index);
        int count = area->linkCount + area->borderVertexCount;
        for (int i = 0; i < count; ++i) {
            CAreaEdge *edge = GetCoverEdge(area->vertexIndices[i], area->vertexIndices[(i + 1) % count]);
            if (edge && edge->CalcCoverScore(index, target, position, bot, minimum, maximum, last))
                found = 1;
        }
    }
    if (found) {
        cover = s_CoverData;
        cover.edge->GetEdgePoints(cover.positions[1], cover.positions[3]);
        cover.edge->GetMidPoint(cover.positions[2]);
        CVector3 temp;
        Extend(temp, cover.positions[2], cover.positions[1]);
        cover.positions[0] = temp;
        Extend(temp, cover.positions[2], cover.positions[3]);
        cover.positions[4] = temp;
        cover.lengthSquared = cover.positions[1].DistanceSquared(cover.positions[3]);
    }
    return found;
}
