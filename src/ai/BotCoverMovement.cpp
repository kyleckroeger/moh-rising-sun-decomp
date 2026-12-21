// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "BotArea.h"

void CBotObject::UpdateCoverMovement() {
    CVector3 origin, enemy;
    ((ISceneNode *)this)->GetPosition(origin);
    enemy = enemyInView->position;
    switch (cover.index) {
    case 1:
        if (!(cover.lengthSquared >= 160.0f) && cover.edge->checkEndpoint[1]) {
            cover.index = 3;
            SetMoveState((eBotMoveState)2);
            CalcAStarPath(cover.positions[3], 0);
            combatMode = 1;
        }
        break;
    case 0:
        if (enemyInView->inView) {
            SetMoveState((eBotMoveState)0);
            aiObject->areaPathFinding.StopAStarPathWalk();
        }
        if (origin.DistanceSquared(cover.positions[0]) <= 0.25f || !CoverPointHasVisibility(origin)) {
            cover.index = 1;
            CalcAStarPath(cover.positions[1], 0);
            combatMode = 1;
        }
        break;
    case 2:
        if (!(enemy.DistanceSquared(cover.positions[1]) >= enemy.DistanceSquared(cover.positions[3])))
            cover.index = 1;
        else
            cover.index = 3;
        combatMode = 1;
        break;
    case 4:
        if (enemyInView->inView) {
            SetMoveState((eBotMoveState)0);
            aiObject->areaPathFinding.StopAStarPathWalk();
        }
        if (origin.DistanceSquared(cover.positions[4]) <= 0.25f || !CoverPointHasVisibility(origin)) {
            cover.index = 3;
            CalcAStarPath(cover.positions[3], 0);
            combatMode = 1;
        }
        break;
    case 3:
        if (!(cover.lengthSquared >= 160.0f) && cover.edge->checkEndpoint[0]) {
            cover.index = 1;
            SetMoveState((eBotMoveState)2);
            CalcAStarPath(cover.positions[1], 0);
            combatMode = 1;
        }
        break;
    }
}
