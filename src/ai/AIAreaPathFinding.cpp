// AI-assisted reconstruction of the path network links; see docs/Paths.md. Names come from the symbol table.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include <list>
#include "PathFindingNetwork.h"
#include "CVector3.h"
#include "TriggerObject.h"
#include <string.h>
#include "AIPathSearch.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "AITargeting.h"
#include "BotArea.h"
#include "ScriptTimers.h"
#include "AIBehavior.h"
#include "AISplinePath.h"
#include <algorithm>
#include <vector>

struct AStarVolume {
    unsigned char network;
    TriggerObject *trigger;
    bool operator==(const AStarVolume &other) const { return network == other.network && trigger == other.trigger; }
};

typedef _STL::list<PathFindingNetworkLink> LinkList;
typedef _STL::map<unsigned char, PathFindingNetwork> NetworkMap;

NetworkMap g_networks;
_STL::list<AStarVolume> g_astar_volumes;

extern CAIFilterGlobal g_aigAIFilterGlobalObject;
extern int g_bInMultiplayerMode;
extern "C" float sqrtf(float);
void DebugMsg(const char *, ...);
CBotArea *GetBotArea(CAreaPathNode *);

static float ASTAR_RETRY_TIME = 1.0f;

static inline float Height(const CVector3 &v) { return v.z; }
static inline void Lift(CVector3 &v) { v.z += 0.4f; }
static inline void SetHeight(CVector3 &v, float z) { v.z = z; }

static inline void Subtract(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

static inline void Reverse(CVector3 &result, const CVector3 &v) {
    result.x = -v.x;
    result.y = -v.y;
    result.z = -v.z;
}

static inline float DotProduct(const CVector3 &a, const CVector3 &b) {
    float dot = a.x * b.x;
    dot += a.y * b.y;
    dot += a.z * b.z;
    return dot;
}

void PathFindingNetwork::RegisterLinkTo(TriggerObject *trigger, int network, int point, int link) {
    bool found = false;
    LinkList::iterator it;
    for (it = links.begin(); it != links.end(); ++it) {
        PathFindingNetworkLink &entry = *it;
        if (entry.network == network && entry.pointIndex == point && entry.linkIndex == link) {
            entry.fromTrigger = trigger;
            found = true;
            break;
        }
    }
    if (!found) {
        PathFindingNetworkLink entry;
        entry.linkIndex = link;
        entry.pointIndex = point;
        entry.network = network;
        entry.fromTrigger = trigger;
        links.push_back(entry);
    }
}

void PathFindingNetwork::RegisterLinkFrom(TriggerObject *trigger, int point, int network, int link) {
    bool found = false;
    LinkList::iterator it;
    for (it = links.begin(); it != links.end(); ++it) {
        PathFindingNetworkLink &entry = *it;
        if (entry.network == network && entry.pointIndex == point && entry.linkIndex == link) {
            entry.toTrigger = trigger;
            found = true;
            break;
        }
    }
    if (!found) {
        PathFindingNetworkLink entry;
        entry.linkIndex = link;
        entry.pointIndex = point;
        entry.network = network;
        entry.toTrigger = trigger;
        links.push_back(entry);
    }
}

int PathFindingNetwork::GetLinkGoingTo(const CVector3 &position, unsigned char network, unsigned char *visited,
                                       TriggerObject **first, TriggerObject **second) {
    CVector3 point;
    int found = 0;
    float closest = 0.0f;
    LinkList::iterator it;
    for (it = links.begin(); it != links.end(); ++it) {
        if ((*it).network == network) {
            if (!first || !second)
                goto linked;
            (*it).toTrigger->GetPosition(point);
            float distance = point.DistanceSquaredXY(position);
            if (!found || !(distance >= closest)) {
                closest = distance;
                found = 1;
                *first = (*it).toTrigger;
                *second = (*it).fromTrigger;
            }
        }
    }
    if (found) {
    linked:
        return 1;
    }
    visited[id] = 1;
    for (it = links.begin(); it != links.end(); ++it) {
        if (!visited[(*it).network]) {
            _STL::map<unsigned char, PathFindingNetwork>::iterator next = g_networks.find((*it).network);
            if ((*next).second.GetLinkGoingTo(position, network, visited, 0, 0)) {
                if (!first || !second)
                    goto linked;
                (*it).toTrigger->GetPosition(point);
                float distance = point.DistanceSquaredXY(position);
                if (!found || !(distance <= closest)) {
                    closest = distance;
                    found = 1;
                    *first = (*it).toTrigger;
                    *second = (*it).fromTrigger;
                }
            }
        }
    }
    return found;
}

int GetNextNetworkLink(const CVector3 &position, unsigned char from, unsigned char to, TriggerObject **first,
                       TriggerObject **second) {
    unsigned char visited[256];
    memset(visited, 0, 256);
    _STL::map<unsigned char, PathFindingNetwork>::iterator found(0);
    found = g_networks.find(from);
    if (found == g_networks.end())
        return 0;
    return (*found).second.GetLinkGoingTo(position, to, visited, first, second);
}

int NetworksAreLinked(unsigned char from, unsigned char to) {
    unsigned char visited[256];
    memset(visited, 0, 256);
    _STL::map<unsigned char, PathFindingNetwork>::iterator found(0);
    found = g_networks.find(from);
    if (found == g_networks.end())
        return 0;
    CVector3 origin;
    origin.Zero();
    return (*found).second.GetLinkGoingTo(origin, to, visited, 0, 0);
}

CAIAreaPathFinding::CAIAreaPathFinding(CAIPhysics *body, CAILocomotion *movement, BSObject *script) {
    locomotion = movement;
    scriptObject = script;
    bestDistanceSquared = 0.0f;
    stalledChecks = 0;
    physics = body;
    onNetwork = 0;
    positionValid = 0;
    lastArea = 0;
    closestPosition = body->position;
    currentVolume = 0;
    volumeCount = 0;
    locomotion->RegisterWalkType(this);
    walkPending = 0;
    currentNode = 0;
    spline = 0;
    pendingJump = 0;
}

int CAIAreaPathFinding::StartAStarPathWalk(BSObject *object, EAStarDestinationInfo info) {
    if (!object || !object->gameObject.Get() || !object->gameObject->GetSceneNode() ||
        !object->gameObject->GetSceneNode()->GetAIObject())
        return 0;
    return StartAStarPathWalk(object->gameObject->GetSceneNode()->GetAIObject(), info);
}

int CAIAreaPathFinding::StartAStarPathWalk(CAIObject *target, EAStarDestinationInfo info) {
    locomotion->StopWalkByType((AIOBJECT_PATH_WALK_TYPE)1);
    StopAStarPathWalk();
    destinationInfo = info;
    targetObject = 0;
    CAreaPathNode *goal = 0;
    CVector3 start;
    if (onNetwork) {
        walkPhase = 1;
        start = physics->position;
    } else {
        walkPhase = 0;
        start = closestPosition;
    }
    startNode = AIPathFinding::GetClosestPathNode(start, -1);
    if (!startNode || !startNode->ContainsPoint(start)) {
        DebugMsg("StartAStarPathWalk: Could not find closest path node to start pos (%f,%f,%f)\n",
                 start.x, start.y, Height(start));
        return 0;
    }
    const CVector3 &pos = target->physics.position;
    CVector3 end(pos);
    int result = FindDestinationOnNetwork(end, &destination, startNode, goal);
    if (result < 0 || (destinationInfo == AStarDestinationUnknown && result == 2))
        return 0;
    goalNode = 0;
    currentPathNode = GetSearchNode(startNode, goal, start, destination);
    if (!currentPathNode) {
        DebugMsg("StartAStartPathWalk: Could not compute AStar path from node %p, to node %p\n",
                 startNode, goal);
        return 0;
    }
    DebugMsg("StartAStarPathWalk: Walking to Path Node ID: %d\n",
             AIPathFinding::GetIndexByPathNode(((CAreaSearchNode *)currentPathNode)->pathNode));
    locomotion->walkType = 2;
    targetObject = target;
    requestedPosition = target->physics.position;
    pathFinished = 0;
    return 1;
}

int CAIAreaPathFinding::SetupAStarPathWalk(const CVector3 &direction, const CVector3 &,
                                         bool commit, EAStarDestinationInfo info) {
    CVector3 start;
    destinationInfo = info;
    if (onNetwork || !positionValid) {
        walkPhase = 1;
        start = physics->position;
    } else {
        walkPhase = 0;
        start = closestPosition;
    }
    CVector3 end;
    end = locomotion->arbitraryPosition;
    targetObject = 0;
    requestedPosition = locomotion->arbitraryPosition;
    startNode = AIPathFinding::GetClosestPathNode(start, -1);
    if (!startNode || !startNode->ContainsPoint(start)) {
        DebugMsg("SetupAStarPathWalk: Could not find closest path node to start pos (%f,%f,%f), start dir (%f,%f,%f)\n",
                 start.x, start.y, Height(start), direction.x, direction.y, direction.z);
        return 0;
    }
    CAreaPathNode *goal;
    int result = FindDestinationOnNetwork(end, &destination, startNode, goal);
    if (result < 0 || (destinationInfo == AStarDestinationUnknown && result == 2))
        return 0;
    goalNode = 0;
    currentPathNode = GetSearchNode(startNode, goal, start, destination);
    if (!currentPathNode) {
        DebugMsg("StartAStartPathWalk: Could not compute AStar path from node %p, to node %p\n",
                 startNode, goal);
        return 0;
    }
    DebugMsg("StartAStarPathWalk: Walking to Path Node ID: %d\n",
             AIPathFinding::GetIndexByPathNode(((CAreaSearchNode *)currentPathNode)->pathNode));
    pathFinished = 0;
    CVector3 next;
    next = ((CAreaSearchNode *)currentPathNode)->position;
    if (walkPhase) {
        bestDistanceSquared = physics->position.DistanceSquared(next);
        stalledChecks = 0;
        locomotion->objectivePosition = next;
    } else {
        locomotion->objectivePosition = start;
    }
    if (commit)
        SetupAStarPathWalkCommit();
    return 1;
}

int CAIAreaPathFinding::SetupBotAStarPathWalk(const CVector3 &, const CVector3 &, bool commit) {
    CVector3 start;
    if (onNetwork || !positionValid) {
        walkPhase = 1;
        start = physics->position;
    } else {
        walkPhase = 0;
        start = closestPosition;
    }
    Lift(start);
    CVector3 end;
    end = locomotion->arbitraryPosition;
    targetObject = 0;
    requestedPosition = locomotion->arbitraryPosition;
    requestedPosition.z += 0.4f;
    startNode = currentNode;
    if (!startNode)
        startNode = AIPathFinding::GetClosestPathNode(start, -1);
    CAreaPathNode *goal;
    if (FindDestinationOnNetwork(end, &destination, startNode, goal) < 0)
        return 0;
    goalNode = 0;
    currentPathNode = GetSearchNode(startNode, goal, start, destination);
    if (!currentPathNode) {
        DebugMsg("StartAStartPathWalk: Could not compute AStar path from node %p, to node %p\n",
                 startNode, goal);
        return 0;
    }
    DebugMsg("StartAStarPathWalk: Walking to Path Node ID: %d\n",
             AIPathFinding::GetIndexByPathNode(((CAreaSearchNode *)currentPathNode)->pathNode));
    if (currentPathNode) {
        pathFinished = 0;
        CVector3 next;
        next = ((CAreaSearchNode *)currentPathNode)->position;
        locomotion->objectivePosition = next;
        spline->SplineSetup(start, destination, (CAreaSearchNode *)currentPathNode);
    } else {
        pathFinished = 1;
        locomotion->objectivePosition = destination;
    }
    if (commit)
        SetupAStarPathWalkCommit();
    return 1;
}

void CAIAreaPathFinding::SetupAStarPathWalkCommit() {
    commitTime = g_aigAIFilterGlobalObject.time + 1.0f;
    locomotion->updateTime = g_aigAIFilterGlobalObject.time + 0.3f;
}

bool CAIAreaPathFinding::SetupAStarPathWalkForPatrol(const CVector3 &point) {
    StopAStarPathWalk();
    locomotion->SetArbitraryWalkMPType((EMovePointType)9);
    locomotion->arbitraryPosition = point;
    locomotion->UpdateArbitraryPoint();
    CVector3 direction;
    Subtract(direction, locomotion->arbitraryPosition, physics->position);
    float length = sqrtf(direction.LengthSquared());
    if (length != 0.0f)
        direction *= 1.0f / length;
    CVector3 reverse;
    Reverse(reverse, direction);
    if (!SetupAStarPathWalk(direction, reverse, true, AStarDestinationUnknown))
        return false;
    return true;
}

int CAIAreaPathFinding::StartAStarPathWalk(EAStarDestinationInfo info) {
    locomotion->StopWalkByType((AIOBJECT_PATH_WALK_TYPE)1);
    StopAStarPathWalk();
    if (locomotion->scriptPosition) {
        CVector3 point;
        point.x = locomotion->scriptPosition->x;
        point.y = locomotion->scriptPosition->y;
        SetHeight(point, locomotion->scriptPosition->z);
        locomotion->arbitraryPosition = point;
    }
    locomotion->UpdateArbitraryPoint();
    CVector3 direction;
    direction.Zero();
    CVector3 reverse;
    Subtract(reverse, physics->position, locomotion->arbitraryPosition);
    float length = sqrtf(reverse.LengthSquared());
    if (length != 0.0f)
        reverse *= 1.0f / length;
    if (g_bInMultiplayerMode) {
        if (!SetupBotAStarPathWalk(direction, reverse, true)) {
            locomotion->walkType = 0;
            return 0;
        }
    } else {
        if (!SetupAStarPathWalk(direction, reverse, true, info)) {
            locomotion->walkType = 0;
            return 0;
        }
    }
    locomotion->walkType = 2;
    return 1;
}

float CAIAreaPathFinding::PathDistance() const {
    CAreaSearchNode *node = (CAreaSearchNode *)solutionPath.head;
    if (!node)
        return 0.0f;
    float distance = 0.0f;
    CAreaSearchNode *previous = node;
    for (node = (CAreaSearchNode *)previous->GetNextElement(); node;
         node = (CAreaSearchNode *)node->GetNextElement()) {
        distance += node->GetCostValue(previous);
        previous = node;
    }
    return distance;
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

void CAIAreaPathFinding::RetryPath(const CVector3 &position, const CVector3 &) {
    followLink = 0;
    CVector3 start;
    if (onNetwork) {
        walkPhase = 1;
        start = position;
    } else {
        walkPhase = 0;
        start = closestPosition;
    }
    startNode = AIPathFinding::GetClosestPathNode(start, -1);
    CAreaPathNode *goal = 0;
    int result;
    if (targetObject)
        result = FindDestinationOnNetwork(requestedPosition, &destination, startNode, goal);
    else
        result = FindDestinationOnNetwork(locomotion->arbitraryPosition, &destination, startNode, goal);
    if (result < 0 || (destinationInfo == AStarDestinationUnknown && result == 2)) {
        locomotion->CantReachTarget();
        return;
    }
    goalNode = 0;
    currentPathNode = GetSearchNode(startNode, goal, start, destination);
    if (currentPathNode) {
        if (walkPhase) {
            CVector3 next;
            next = ((CAreaSearchNode *)currentPathNode)->position;
            locomotion->objectivePosition = next;
            bestDistanceSquared = physics->position.DistanceSquared(next);
            stalledChecks = 0;
            if (g_bInMultiplayerMode) {
                CVector3 from(start);
                spline->SplineSetup(from, destination, (CAreaSearchNode *)currentPathNode);
            }
        }
    } else {
        locomotion->CantReachTarget();
        locomotion->objectivePosition = destination;
        startNode = 0;
        goalNode = 0;
    }
    commitTime = g_aigAIFilterGlobalObject.time + 1.0f;
}

void CAIAreaPathFinding::WalkAStarPath() {
    UpdateAStarPathWalk();
    float distance;
    if ((int)locomotion->movePointType == 4)
        distance = physics->position.Distance(destination);
    else
        distance = physics->position.DistanceXY(destination);
    if (!(distance - locomotion->arrivalDistance >= 0.5f) && walkPhase == 1) {
        if (followLink) {
            walkPhase = 2;
            followLink = 0;
            UpdateAStarPathWalk();
        } else {
            pathFinished = 1;
            BSObjectTriggerEvent(scriptObject, 154, 0, 0, true);
        }
    }
}

void CAIAreaPathFinding::ClearSearchNodeQueue(CAreaSearchNodeQueue &queue) { queue.Clear(); }

void CAIAreaPathFinding::ClearSearchNodeList(CAreaSearchNodeList &list) {
    while (!list.IsEmpty()) {
        CAreaSearchNode *node = (CAreaSearchNode *)list.head;
        list.RemoveElement(node);
        CAreaSearchNode::DeleteNode(node);
    }
}

CAreaSearchNode *CAIAreaPathFinding::AddChildrenToSearchNodeQueue(CAreaSearchNode *parent,
        const CAreaPathNode *goal, CAreaSearchNodeQueue &queue, CAreaSearchNodeList &list,
        const CVector3 &start, const CVector3 &target) {
    CAreaPathNode *area = parent->pathNode;
    for (unsigned char i = 0; i < area->linkCount; ++i) {
        CAreaPathNode *next = AIPathFinding::GetPathNodeByIndex(area->links[i].NodeIndex());
        if (!next->inArea || (parent->freeLink && parent->freeLink->pathNode == next))
            continue;
        CAreaSearchNode *child = CAreaSearchNode::GetFreeNode();
        if (!child)
            return 0;
        CAreaSearchNode *old = child->Setup(parent, next, goal, start, target, area->links[i].nodeAndType >> 14);
        if (old) {
            if (!old->open && !(child->priority >= old->priority)) {
                child->pathNode->searchNode = child;
                queue.ReplaceElement(old, child);
                CAreaSearchNode::DeleteNode(old);
            } else {
                CAreaSearchNode::DeleteNode(child);
            }
        } else {
            if (goal == next)
                return child;
            queue.Insert(child);
        }
    }
    if (g_bInMultiplayerMode) {
        JumpData *jump = GetBotArea(area)->GetJumpData();
        if (jump) {
            CAreaPathNode *next = AIPathFinding::GetPathNodeByIndex(jump->destinationIndex);
            return AddChildNode(parent, next, goal, queue, list, jump->point, target);
        }
    }
    return 0;
}

CAreaSearchNode *CAIAreaPathFinding::AddChildNode(CAreaSearchNode *parent, CAreaPathNode *area,
        const CAreaPathNode *goal, CAreaSearchNodeQueue &queue, CAreaSearchNodeList &,
        const CVector3 &start, const CVector3 &target) {
    if (parent->freeLink && parent->freeLink->pathNode == area)
        return 0;
    CAreaSearchNode *child = CAreaSearchNode::GetFreeNode();
    if (!child)
        return 0;
    CAreaSearchNode *old = child->Setup(0, area, goal, start, target, 0);
    child->freeLink = parent;
    if (old) {
        if (!old->open && !(child->priority >= old->priority)) {
            child->pathNode->searchNode = child;
            parent->jumpLink = 1;
            queue.ReplaceElement(old, child);
            CAreaSearchNode::DeleteNode(old);
        } else {
            CAreaSearchNode::DeleteNode(child);
        }
    } else {
        parent->jumpLink = 1;
        if (goal == area)
            return child;
        queue.Insert(child);
    }
    return 0;
}

static CAreaSearchNode *GetBestPath(CAreaSearchNodeList &list) {
    CAreaSearchNode *best = 0;
    float closest = 0.0f;
    for (CAreaSearchNode *node = (CAreaSearchNode *)list.head; node;
         node = (CAreaSearchNode *)node->GetNextElement()) {
        float cost = node->bestCost;
        if (!best || !(cost >= closest)) {
            closest = cost;
            best = node;
        }
    }
    return best;
}

void CAIAreaPathFinding::TrimSolutionNodeQueue(CAreaSearchNode *solution, CAreaSearchNodeList &list) {
    CAreaSearchNode *node;
    for (node = solution; node; node = node->freeLink) {
        node->pathNode->searchNode = 0;
        node->open ^= 1;
    }
    for (node = (CAreaSearchNode *)list.head; node;) {
        CAreaSearchNode *next = (CAreaSearchNode *)node->GetNextElement();
        list.RemoveElement(node);
        if (node->open) {
            node->open ^= 1;
            CAreaSearchNode::DeleteNode(node);
        }
        node = next;
    }
    for (node = solution; node; node = node->freeLink)
        list.AddElementAtBeginning(node);
}

void CAIAreaPathFinding::CleanupAStarPathWalk() {
    CAreaSearchNode *node;
    while ((node = (CAreaSearchNode *)solutionPath.head) != 0) {
        solutionPath.RemoveElement(node);
        CAreaSearchNode::DeleteNode(node);
    }
}

CAreaSearchNode *CAIAreaPathFinding::GetSearchNode(CAreaPathNode *area, CAreaPathNode *goal,
        const CVector3 &start, const CVector3 &target) {
    if (!area) {
        CVector3 position;
        position = physics->position;
        area = AIPathFinding::GetClosestPathNode(position, -1);
        startNode = area;
        if (!area || !area->ContainsPoint(position))
            return 0;
    }
    CAreaSearchNode *first = (CAreaSearchNode *)solutionPath.head;
    if (goal == goalNode && first) {
        solutionPath.RemoveElement(first);
        CAreaSearchNode::DeleteNode(first);
        CLinkedListElement *next = solutionPath.head;
        if (next)
            currentPathNode = next;
        else
            currentPathNode = 0;
        return (CAreaSearchNode *)currentPathNode;
    }
    if (goal)
        goalNode = goal;
    CAreaSearchNodeQueue queue;
    int found = ComputeAStarPath(area, goalNode, 500.0f, queue,
                                 solutionPath, start, target);
    currentPathNode = solutionPath.head;
    if (!found)
        return 0;
    return (CAreaSearchNode *)currentPathNode;
}

int CAIAreaPathFinding::ComputeAStarPath(CAreaPathNode *area, const CAreaPathNode *goal,
        float limit, CAreaSearchNodeQueue &queue, CAreaSearchNodeList &list,
        const CVector3 &start, const CVector3 &target) {
    queue.end = 1;
    ClearSearchNodeList(list);
    CAreaSearchNode *solution = 0;
    if (area == goal) {
        solution = CAreaSearchNode::GetFreeNode();
        if (!solution)
            return 0;
        solution->Setup(0, area, goal, start, target, 0);
    } else {
        CAreaSearchNode *node = CAreaSearchNode::GetFreeNode();
        if (!node)
            return 0;
        node->Setup(0, area, goal, start, target, 0);
        queue.Insert(node);
        while (queue.end > 1) {
            node = queue.PopFirst();
            if (!(node->priority <= limit) && !(node->pathCost <= limit * 0.25f)) {
                CAreaSearchNode::DeleteNode(node);
                break;
            }
            node->open = 1;
            list.AddElementAtEnd(node);
            solution = AddChildrenToSearchNodeQueue(node, goal, queue, list, start, target);
            if (solution)
                break;
        }
        ClearSearchNodeQueue(queue);
    }
    int found = solution != 0;
    if (solution) {
        if (!solution->open)
            solution->open = 1;
        list.AddElementAtEnd(solution);
    } else {
        solution = GetBestPath(list);
    }
    if (solution) {
        TrimSolutionNodeQueue(solution, list);
        OptimizePath((CAreaSearchNode *)list.head, list);
    }
    return found;
}

void CAIAreaPathFinding::StopAStarPathWalk() {
    startNode = 0;
    goalNode = 0;
    currentPathNode = 0;
    locomotion->ClearWalkType();
    linkEnd = 0;
    linkStart = 0;
    followLink = 0;
    locomotion->teleportPending = 0;
    CleanupAStarPathWalk();
}

void CAIAreaPathFinding::RemovePointersTo(CAIObject *object) {
    if (targetObject == object) {
        BSObjectTriggerEvent(scriptObject, 66, 0, 0, true);
        StopAStarPathWalk();
        targetObject = 0;
    }
}

void CAIAreaPathFinding::FinishPath() { pathFinished = 1; }
int CAIAreaPathFinding::GetWalkType() { return 2; }
void CAIAreaPathFinding::StopWalk() { StopAStarPathWalk(); }

void CAIAreaPathFinding::OptimizePath(CAreaSearchNode *first, CAreaSearchNodeList &list) {
    CAreaSearchNode *node = first;
    CAreaSearchNode *next = node->GetNextNonOptimizedNode();
    CAreaSearchNode *after = next ? next->GetNextNonOptimizedNode() : 0;
    if (next) {
        if (!after) {
            if (first->DirectPathToPositionOk(destination, (CAreaSearchNode *)list.tail))
                next->WalkDirect(first, destination);
        } else {
            while (node && next && after) {
                if (node->DirectPathToPositionOk(destination, (CAreaSearchNode *)list.tail)) {
                    while (next->GetNextElement()) {
                        next->optimized = 1;
                        next = next->GetNextNonOptimizedNode();
                    }
                    next->WalkDirect(node, destination);
                    break;
                }
                if (node->DirectPathToSearchNodeOk(after) ||
                    (g_bInMultiplayerMode && next->position.x == after->position.x && next->position.y == after->position.y)) {
                    next->optimized = 1;
                    next = after;
                    if (after)
                        after = after->GetNextNonOptimizedNode();
                } else {
                    node = next;
                    next = after;
                    after = next->GetNextNonOptimizedNode();
                }
            }
        }
    }
    list.DeleteOptimizedNodes();
}

void CAIAreaPathFinding::Update() {
    CAreaPathNode *node = AIPathFinding::GetClosestPathNode(physics->position, -1);
    if (node && node->ContainsPoint(physics->position)) {
        positionValid = 1;
        onNetwork = 1;
        closestPosition = physics->position;
        currentNode = node;
    } else {
        onNetwork = 0;
    }
}

CAreaPathNode *CAIAreaPathFinding::GreedySearchAwayFromPoint(const CVector3 &point, float distance,
                                                             bool flag) {
    CVector3 delta;
    int changed = 1;
    CVector3 start;
    if (onNetwork)
        start = physics->position;
    else
        start = closestPosition;
    CAreaPathNode *node = AIPathFinding::GetClosestPathNode(start, -1);
    if (!node || !node->ContainsPoint(start))
        return 0;
    CAreaPathNode *best = node;
    // The executable builds this difference even though the calls use both points.
    Subtract(delta, point, start);
    float score = best->GetFurthestVertex(start, point, 0, flag);
    float threshold = distance * distance;
    while (!(score >= threshold) && changed) {
        changed = 0;
        for (unsigned char i = 0; i < best->linkCount; ++i) {
            node = AIPathFinding::GetPathNodeByIndex(best->links[i].NodeIndex());
            if (node) {
                float value = node->GetFurthestVertex(start, point, 0, flag);
                if (!(value <= score)) {
                    best = node;
                    score = value;
                    changed = 1;
                }
            }
        }
    }
    if (score >= threshold)
        return best;
    return 0;
}

void CAIAreaPathFinding::UpdateOffAStarPosition() {
    if (lastArea && lastArea->ContainsPoint(physics->position)) {
        closestPosition = physics->position;
        return;
    }
    CAreaPathNode *area = AIPathFinding::GetClosestPathNode(physics->position, -1);
    if (!area || !area->ContainsPoint(physics->position)) {
        if (!lastArea)
            return;
        lastArea->GetClosestPointSquared(physics->position, &closestPosition);
        while (true) {
            area = lastArea->GetCloserLink(physics->position);
            if (!area)
                return;
            lastArea = area;
            lastArea->GetClosestPointSquared(physics->position, &closestPosition);
        }
    } else {
        closestPosition = physics->position;
        lastArea = area;
    }
}

void CAIAreaPathFinding::GetClosestPositionOnAStar(CVector3 *position) const { *position = closestPosition; }

void CAIAreaPathFinding::EnterAStarVolume(int volume) {
    currentVolume = volume;
    volumeCount++;
}

void CAIAreaPathFinding::ExitAStarVolume(int) {
    if (--volumeCount == 0)
        currentVolume = volumeCount;
}

void CAIAreaPathFinding::RegisterAStarLinkPoint(TriggerObject *trigger, int from, int to, int link) {
    NetworkMap::iterator it;
    it = g_networks.find(from);
    if (it == g_networks.end()) {
        PathFindingNetwork network(from);
        network.RegisterLinkFrom(trigger, from, to, link);
        g_networks[from] = network;
    } else {
        (*it).second.RegisterLinkFrom(trigger, from, to, link);
    }
    it = g_networks.find(to);
    if (it == g_networks.end()) {
        PathFindingNetwork network(to);
        network.RegisterLinkTo(trigger, from, to, link);
        g_networks[to] = network;
    } else {
        (*it).second.RegisterLinkTo(trigger, from, to, link);
    }
}

void CAIAreaPathFinding::ResetAStarVolumes() {
    g_networks.clear();
    g_astar_volumes.clear();
}

void CAIAreaPathFinding::RegisterAStarVolume(TriggerObject *trigger, int network) {
    AStarVolume volume;
    volume.network = network;
    volume.trigger = trigger;
    _STL::list<AStarVolume>::iterator found;
    found = _STL::find(g_astar_volumes.begin(), g_astar_volumes.end(), volume);
    if (found == g_astar_volumes.end())
        g_astar_volumes.push_back(volume);
}

unsigned char CAIAreaPathFinding::WhichNetwork(const CVector3 &point) {
    _STL::list<AStarVolume>::iterator it;
    for (it = g_astar_volumes.begin(); it != g_astar_volumes.end(); ++it) {
        if (IsPointInTrigger(point, *(*it).trigger))
            return (*it).network;
    }
    return 0;
}

int CAIAreaPathFinding::FindDestinationOnNetwork(const CVector3 &target, CVector3 *end,
                                                CAreaPathNode *start, CAreaPathNode *&goal) {
    CVector3 position = target;
    unsigned char from = start->network;
    unsigned char to = WhichNetwork(position);
    if (from != to) {
        DebugMsg("FinalDestinationOnNetwork: Couldn't walk to position as it is on a different network\n");
        if (!NetworksAreLinked(from, to))
            return -1;
        followLink = 1;
        GetNextNetworkLink(physics->position, from, to, &linkStart, &linkEnd);
        linkStart->GetPosition(*end);
        goal = AIPathFinding::GetClosestPathNode(*end, from);
        return 3;
    }
    goal = AIPathFinding::GetClosestPathNode(position, from);
    if (!goal) {
        DebugMsg("FindDestinationOnNetwork: Could not find closest path node to end pos (%f,%f,%f)\n",
                 position.x, position.y, Height(position));
        return -2;
    }
    bool border = goal->GetClosestPointOnBorder(position, *end);
    end->z = Height(position);
    if (end->DistanceSquaredXY(physics->position) < 0.25f)
        return -3;
    if (!border)
        return 1;
    return 2;
}

void CAIAreaPathFinding::TeleportToNextPositionOnPath() {
    CVector3 position;
    position = locomotion->GetCurrentObjectivePosition();
    locomotion->TeleportTo(position);
}

int CAIAreaPathFinding::GetNextWalkToPos(CVector3 &position) {
    if (currentPathNode) {
        CAreaSearchNode *next = (CAreaSearchNode *)currentPathNode->GetNextElement();
        if (next) {
            position = next->position;
            return 1;
        }
    }
    return 0;
}

void CAIAreaPathFinding::SkipCurrentNode() {
    CVector3 start = physics->position;
    currentPathNode = GetSearchNode(startNode, goalNode, start, destination);
    CVector3 next;
    next = ((CAreaSearchNode *)currentPathNode)->position;
    locomotion->objectivePosition = next;
    DebugMsg("SkipCurrentNode: Walking to Path Node ID: %d\n",
             AIPathFinding::GetIndexByPathNode(((CAreaSearchNode *)currentPathNode)->pathNode));
}

int CAIAreaPathFinding::SetupBotAStarPathWalk(const CVector3 &point, CAreaPathNode *area) {
    StopAStarPathWalk();
    CVector3 start;
    if (onNetwork || !positionValid) {
        walkPhase = 1;
        start = physics->position;
    } else {
        walkPhase = 0;
        start = closestPosition;
    }
    targetObject = 0;
    destinationInfo = (EAStarDestinationInfo)1;
    startNode = currentNode;
    if (!startNode) {
        startNode = AIPathFinding::GetClosestPathNode(start, -1);
        if (!startNode) {
            DebugMsg("SetupABotStarPathWalk: Could not find closest path node to start pos (%f,%f,%f)\n",
                     start.x, start.y, Height(start));
            return 0;
        }
    }
    CAreaPathNode *goal;
    if (!area) {
        if (FindDestinationOnNetwork(point, &destination, startNode, goal) < 0) {
            locomotion->objectivePosition = start;
            pathFinished = 1;
            destination = start;
            return 0;
        }
    } else {
        goal = area;
        destination = point;
    }
    goalNode = 0;
    currentPathNode = GetSearchNode(startNode, goal, start, destination);
    if (!currentPathNode) {
        DebugMsg("SetupABotStarPathWalk: Could not compute AStar path from node %d, to node %d\n",
                 AIPathFinding::GetIndexByPathNode(startNode), AIPathFinding::GetIndexByPathNode(goal));
        DebugMsg("Start pos (%f,%f,%f)\n", start.x, start.y, Height(start));
        DebugMsg("Target pos (%f,%f,%f)\n", point.x, point.y, point.z);
        DebugMsg("FinalDest pos (%f,%f,%f)\n", destination.x, destination.y, destination.z);
        return 0;
    }
    DebugMsg("SetupABotStarPathWalk: Walking to Path Node ID: %d\n",
             AIPathFinding::GetIndexByPathNode(((CAreaSearchNode *)currentPathNode)->pathNode));
    if (currentPathNode) {
        pathFinished = 0;
        CVector3 next;
        next = ((CAreaSearchNode *)currentPathNode)->position;
        locomotion->objectivePosition = next;
        spline->SplineSetup(start, destination, (CAreaSearchNode *)currentPathNode);
    } else {
        pathFinished = 1;
        locomotion->objectivePosition = destination;
    }
    SetupAStarPathWalkCommit();
    return 1;
}
