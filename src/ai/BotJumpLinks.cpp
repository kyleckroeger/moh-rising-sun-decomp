// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "BotArea.h"

#if defined(DECOMP_COMPARE)
int FindContainingArea(CVector3 &);
CBotArea *GetBotArea(short);
extern JumpData s_JumpData[];

void SetJumpLinks(JumpData *jump) {
    CVector3 start(jump->StartPoint());
    CVector3 end(jump->JumpPoint());
    CAreaPathNode *from = AIPathFinding::GetClosestPathNode(start, -1);
    CAreaPathNode *to = AIPathFinding::GetClosestPathNode(end, -1);
    if (!from->ContainsPoint(start))
        from = AIPathFinding::GetPathNodeByIndex(FindContainingArea(start));
    if (!to->ContainsPoint(end))
        to = AIPathFinding::GetPathNodeByIndex(FindContainingArea(end));
    int index = AIPathFinding::GetIndexByPathNode(from);
    GetBotArea(index)->jumpIndex = jump - s_JumpData;
    jump->startIndex = index;
    jump->destinationIndex = AIPathFinding::GetIndexByPathNode(to);
}
#endif
