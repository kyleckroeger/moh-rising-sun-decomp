// AI-assisted reconstruction from GR8E69. See docs/research/bot-weapons.md.
#include "AIBot.h"
#include "AISplinePath.h"
#include "MathFun.h"

bool ClipLineToBorderEdge(CAreaPathNode *, CVector3 &, CVector3 &, CAreaPathNode **);

CVector3 CBotObject::EstimateEnemyPosition() {
    CVector3 origin = enemyInView->position;
    CVector3 result = origin;
    CVector3 delta = enemyInView->displacement;
    if (delta.x != 0.0f || delta.y != 0.0f) {
        delta *= MathFunRandomReal(10.0f, 50.0f);
        result += delta;
        CAreaPathNode *node;
        ClipLineToBorderEdge(AIPathFinding::GetClosestPathNode(origin, -1), origin, result, &node);
    }
    return result;
}
