// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"
#include "AIBot.h"
#include "SceneNode.h"

static inline void Subtract(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

int IsPointVisible(const CVector3 &, const CVector3 &);

int CAreaEdge::GetThreatPositions(CBotObject *bot) {
    static float MIN_TP_DIST = 3.0f;
    CVector3 position, middle, delta;
    ((ISceneNode *)bot)->GetPosition(position);
    if (!checkEndpoint[0] && !checkEndpoint[1])
        return 0;
    GetMidPoint(middle);
    int found = 0;
    Subtract(delta, position, middle);
    if (!(delta.x * normal.x + delta.y * normal.y <= 0.0f)) {
        CVector3 ends[2];
        GetEdgePoints(ends[0], ends[1]);
        for (int i = 0; i < 2; ++i) {
            if (checkEndpoint[i] && bot->threatCount < 5 &&
                !(position.DistanceSquaredXY(ends[i]) <= MIN_TP_DIST * MIN_TP_DIST) &&
                IsPointVisible(position, ends[i])) {
                bot->threatPositions[bot->threatCount++] = ends[i];
                found = 1;
            }
        }
    }
    return found;
}
