// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIPathSearch.h"
#include "BotArea.h"
#include "TriggerObject.h"

extern int g_bInMultiplayerMode;
extern "C" float sqrtf(float);
CBotArea *GetBotArea(CAreaPathNode *);

static float ASTAR_RETRY_TIME = 1.0f;

static inline void Subtract(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

static inline float DotProduct(const CVector3 &a, const CVector3 &b) {
    float dot = a.x * b.x;
    dot += a.y * b.y;
    dot += a.z * b.z;
    return dot;
}

void CAIAreaPathFinding::UpdateAStarPathWalk() {
    if (g_bInMultiplayerMode && walkPending)
        return;
    CVector3 position;
    position = physics->position;
    if (targetObject) {
        requestedPosition = targetObject->physics.position;
    } else if (!(g_aigAIFilterGlobalObject.time <= locomotion->updateTime)) {
        locomotion->UpdateArbitraryPoint();
        requestedPosition = locomotion->arbitraryPosition;
    }
    CVector3 reverse;
    Subtract(reverse, position, destination);
    float length = sqrtf(reverse.LengthSquared());
    if (length != 0.0f)
        reverse *= 1.0f / length;
    if (walkPhase == 0) {
        locomotion->objectivePosition = closestPosition;
        if (onNetwork) {
            walkPhase = 1;
            RetryPath(position, reverse);
        }
        return;
    }
    if (walkPhase == 2) {
        CVector3 exit;
        linkEnd->GetPosition(exit);
        locomotion->objectivePosition = exit;
        destination = exit;
        if (!(physics->position.DistanceXY(exit) >= 0.5f)) {
            walkPhase = 1;
            currentPathNode = 0;
            pathFinished = 0;
            RetryPath(position, reverse);
        }
        return;
    }
    if (startNode && goalNode && !pathFinished) {
        if (!(g_aigAIFilterGlobalObject.time < locomotion->updateTime)) {
            CAreaPathNode *goal;
            if (targetObject && !followLink) {
                goal = AIPathFinding::GetClosestPathNode(requestedPosition, -1);
                if (goal) {
                    goal->GetClosestPointOnBorder(requestedPosition, destination);
                    destination.z = requestedPosition.z;
                }
            } else {
                goal = AIPathFinding::GetClosestPathNode(destination, -1);
            }
            if (!goal)
                goal = goalNode;
            if (goal != goalNode && startNode != goal) {
                currentPathNode = GetSearchNode(0, goal, position, destination);
                if (!currentPathNode) {
                    locomotion->CantReachTarget();
                    return;
                }
            } else if (startNode == goal) {
                goalNode = goal;
            }
            locomotion->updateTime = g_aigAIFilterGlobalObject.time + 0.3f;
        }
        if (startNode == goalNode) {
            locomotion->objectivePosition = destination;
            return;
        }
        if (currentPathNode) {
            if (!((CAreaSearchNode *)currentPathNode)->pathNode->inArea) {
                currentPathNode = GetSearchNode(0, 0, position, destination);
                if (!currentPathNode) {
                    locomotion->CantReachTarget();
                    return;
                }
            }
            CVector3 closest;
            startNode->GetClosestPosition(physics->position, closest);
            CVector3 next;
            next = ((CAreaSearchNode *)currentPathNode)->position;
            locomotion->objectivePosition = next;
            CVector3 approach;
            Subtract(approach, locomotion->GetCurrentObjectivePosition(), closest);
            CVector3 beyond;
            const CVector3 &body = physics->position;
            Subtract(beyond, body, locomotion->GetCurrentObjectivePosition());
            const CVector3 &objective = locomotion->GetCurrentObjectivePosition();
            float distance = physics->position.DistanceSquaredXY(objective);
            if (distance <= 0.25f || (!(distance >= 4.0f) && !(DotProduct(beyond, approach) <= 0.0f))) {
                if (g_bInMultiplayerMode && ((CAreaSearchNode *)currentPathNode)->jumpLink) {
                    JumpData *jump = GetBotArea(((CAreaSearchNode *)currentPathNode)->pathNode)->GetJumpData();
                    CAreaSearchNode *after = (CAreaSearchNode *)currentPathNode->GetNextElement();
                AIPathFinding::GetIndexByPathNode(((CAreaSearchNode *)currentPathNode)->pathNode);
                    if (jump->destinationIndex == AIPathFinding::GetIndexByPathNode(after->pathNode)) {
                        pendingJump = jump;
                        walkPending = 1;
                    }
                }
                startNode = ((CAreaSearchNode *)currentPathNode)->pathNode;
                int atGoal = ((CAreaSearchNode *)currentPathNode)->pathNode == goalNode;
                currentPathNode = GetSearchNode(startNode, goalNode, position, destination);
                if (g_bInMultiplayerMode && spline)
                    spline->AddSplinePoint((CAreaSearchNode *)currentPathNode, startNode);
                if (!currentPathNode) {
                    bestDistanceSquared = physics->position.DistanceSquared(destination);
                    stalledChecks = 0;
                    pathFinished = 1;
                    locomotion->objectivePosition = destination;
                    if (!atGoal) {
                        locomotion->CantReachTarget();
                        return;
                    }
                } else {
                    CVector3 point;
                    point = ((CAreaSearchNode *)currentPathNode)->position;
                    bestDistanceSquared = physics->position.DistanceSquared(point);
                    stalledChecks = 0;
                    locomotion->objectivePosition = point;
                }
            }
        }
        if (!(g_aigAIFilterGlobalObject.time < commitTime)) {
            const CVector3 &objective = locomotion->GetCurrentObjectivePosition();
            float distance = physics->position.DistanceSquared(objective);
            if (!(distance < bestDistanceSquared)) {
                ++stalledChecks;
                if (!g_bInMultiplayerMode && stalledChecks > 3) {
                    TeleportToNextPositionOnPath();
                    stalledChecks = 0;
                    bestDistanceSquared = 1000.0f;
                }
            } else {
                bestDistanceSquared = distance;
            }
            commitTime = g_aigAIFilterGlobalObject.time + ASTAR_RETRY_TIME;
        }
        return;
    }
    if (!pathFinished) {
        if (!(g_aigAIFilterGlobalObject.time < commitTime)) {
            RetryPath(position, reverse);
            return;
        }
    } else {
        if (targetObject && !followLink) {
            CAreaPathNode *goal = AIPathFinding::GetClosestPathNode(requestedPosition, -1);
            if (goal) {
                goal->GetClosestPointOnBorder(requestedPosition, destination);
                destination.z = requestedPosition.z;
            }
        }
        bestDistanceSquared = physics->position.DistanceSquared(destination);
        locomotion->objectivePosition = destination;
        return;
    }
    locomotion->CantReachTarget();
}
