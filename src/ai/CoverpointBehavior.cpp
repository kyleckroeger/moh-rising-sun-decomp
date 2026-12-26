// AI-assisted reconstruction from GR8E69: the behavior that takes a soldier to a cover point, and the list of a level's
// cover points that it chooses from. Method names come from the symbol table; member names are inferred. See
// docs/Behaviors.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "SceneObjects.h"
#include "SceneNode.h"
#include "Weapon.h"
#include "AIBehavior.h"
#include "ScriptTimers.h"
#include "TriggerObject.h"
#include "BSGameObject.h"
#include "ScriptRuntime.h"
#include <list>
#include <algorithm>
#include "LevelAllocationScope.h"

typedef _STL::list<CCoverPoint *> CoverPointList;
extern int g_bInMultiplayerMode, g_bCoopMultiplayer;
CCoverPoint *ChooseCoverPointByType(const CVector3 &, const CVector3 *, ECoverPointSelectionType, float, float, CAIObject *);
CCoverPoint *GetClosestUsableCoverPoint(const CVector3 &, float, CAIObject *);
int MathFunCloseToZero(float, float);
void DebugMsg(const char *, ...);

CCoverpointBehavior::CCoverpointBehavior()
    : heuristicScore(0.0f), coverScript(0), arrived(0), stopping(0), ended(0), coverPoint(0), soldier(0), field30(0.0f), forced(0) {}

CCoverpointBehavior::~CCoverpointBehavior() {}
float CCoverpointBehavior::GetCurrentHeuristicScore() { return heuristicScore; }
int CCoverpointBehavior::GetHeuristicUpdateFrequency() { return coverScript ? 1 : 60; }

int CCoverpointBehavior::UpdateHeuristicScore() {
    CSoldierObject *actor = 0;
    soldier = (CAISoldierObject *)aiObject;
    if (aiObject && aiObject->GetSceneNode() &&
        aiObject->GetSceneNode()->AsSoldierObject())
        actor = aiObject->GetSceneNode()->AsSoldierObject();
    float score;
    if (!actor || !actor->GetCurrentWeapon() || !actor->GetCurrentWeapon()->SupportsCoverpointBehavior()) {
        score = 0.0f;
    } else {
        if (!coverScript) {
            if (ChooseCoverpoint()) {
                // Both paths score 70. Only a forced choice consumes the flag.
                if (forced) {
                    forced = 0;
                    score = 70.0f;
                } else {
                    score = 70.0f;
                }
            } else {
                score = 0.0f;
            }
        } else {
            CheckCoverpointUsefulness();
            if (ended || stopping)
                score = 0.0f;
            else
                score = 70.0f;
        }
    }
    int changed = 0;
    if (heuristicScore != score) {
        heuristicScore = score;
        changed = 1;
    }
    return changed;
}

static inline float Distance(const CVector3 &a, const CVector3 &b) { return a.Distance(b); }

int CCoverpointBehavior::StartBehavior() {
    coverPoint = ChooseCoverpoint();
    BSObject *owner = aiObject->scriptObject;
    CVector3 position;
    int usable;
    if (!coverPoint)
        usable = 0;
    else {
        ((TriggerObject *)coverPoint)->GetPosition(position);
        usable = soldier->activityZone.IsPointUsable(position);
    }
    if (!usable) {
        heuristicScore = 0.0f;
        ((CAnimObject *)soldier->soldierObject)->SetAttached(false);
        return 0;
    }
    coverScript = ((TriggerObject *)coverPoint)->scriptObject;
    if (!coverPoint->FlagAsOccupied())
        BSObjectTriggerEvent(coverScript, 60, (void *)aiObject->highLevelState, owner, true);
    soldier->OverrideLOSPosition(coverPoint->GetPeekLocation());
    if (!(Distance(aiObject->physics.position, position) >= 0.3f))
        arrived = 1;
    BSObjectTriggerEvent(coverScript, 269, (void *)aiObject->highLevelState, owner, true);
    BSObjectTriggerEvent(owner, 336, 0, coverScript, true);
    return 1;
}

void CCoverpointBehavior::StopBehavior(bool immediate) {
    if (immediate) {
        if (coverScript) {
            BSObjectTriggerEvent(coverScript, 271, (void *)aiObject->highLevelState, *(BSObject **)((char *)aiObject->filter + 8), true);
            LeaveCoverPoint();
        }
    } else {
        if (coverScript)
            BSObjectTriggerEvent(coverScript, 270, (void *)aiObject->highLevelState, *(BSObject **)((char *)aiObject->filter + 8), true);
        else
            BSObjectTriggerEvent(*(BSObject **)((char *)aiObject->filter + 8), 272, (void *)aiObject->highLevelState, 0, true);
        stopping = 1;
    }
}

void CCoverpointBehavior::ReleaseResources() {
    if (coverScript) {
        LeaveCoverPoint();
        stopping = 0;
    }
}

// Same prefix used by CAITactics.
struct CoverScriptData {
    unsigned char unknown00[0x40];
    int aggression;
    unsigned char unknown44[0x60 - 0x44];
    float engagementRange;
};

CCoverPoint *CCoverpointBehavior::ChooseCoverpoint() {
    CoverScriptData *data = (CoverScriptData *)aiObject->filter->scriptObject->gameObject->GetScriptData();
    CCoverPoint *point;
    if (data->aggression == 2) {
        point = ChooseCoverPoint(CoverSelection0, 0, 25.0f, data->engagementRange);
        if (!point)
            point = ChooseCoverPoint(CoverSelection1, 0, 25.0f, data->engagementRange);
        if (!point)
            point = ChooseCoverPoint(CoverSelection6, 0, 25.0f, data->engagementRange);
    } else if (data->aggression == 0) {
        point = ChooseCoverPoint(CoverSelection5, 0, 25.0f, data->engagementRange);
        if (!point)
            point = ChooseCoverPoint(CoverSelection4, 0, 25.0f, data->engagementRange);
        if (!point)
            point = ChooseCoverPoint(CoverSelection6, 0, 25.0f, data->engagementRange);
    } else {
        point = ChooseCoverPoint(CoverSelection6, 0, 25.0f, data->engagementRange);
    }
    if (point && ((TriggerObject *)point)->scriptObject->nativeObject->GetEnum("Style") == 5) {
        if (aiObject->GetSceneNode()->AsSoldierObject()->GetCurrentWeaponType() == 1)
            return 0;
    }
    return point;
}

void CCoverpointBehavior::ForceToCoverPoint() { forced = 1; }

int CCoverpointBehavior::GetCapabilities(ECapability capability) {
    switch (capability) {
    case 6:
        return 1;
    case 10:
        return 1;
    case 2:
    case 3:
        if (arrived)
            return coverPoint->GetStyle() != 4 && coverPoint->GetStyle() != 5;
        break;
    case 1:
        return 1;
    case 7:
        if (arrived)
            return 1;
        break;
    case 5:
        break;
    }
    return 0;
}

void CCoverpointBehavior::Arrived() { arrived = 1; }
void CCoverpointBehavior::EndCoverpoint() { ended = 1; }

void CCoverpointBehavior::CheckCoverpointUsefulness() {
    if (!coverPoint) {
        ended = 1;
        return;
    }
    if (!arrived) {
        CVector3 point;
        coverPoint->GetModifiedPosition(point);
        if (coverPoint->IsBlocked(point)) {
            ended = 1;
            return;
        }
    }
    if (!coverPoint->IsValid())
        ended = 1;
    if (g_aigAIFilterGlobalObject.time < field30)
        return;
    field30 = g_aigAIFilterGlobalObject.time + 0.2f;
    CVector3 point, threat;
    int check = 0;
    coverPoint->GetModifiedPosition(point);
    if (aiObject->targeting.GetTarget().HasTarget()) {
        threat = aiObject->targeting.GetTarget().GetPosition();
        check = 1;
    } else {
        CAISoldierObject *actor = aiObject->AsAISoldierObject();
        if (actor && actor->threatEvaluation.HaveThreat()) {
            threat = actor->threatEvaluation.GetPositionOfMostImportantThreat();
            check = 1;
        }
    }
    if (check && !coverPoint->ProvidesCover(point, &threat, aiObject))
        ended = 1;
}

void CCoverpointBehavior::LeaveCoverPoint() {
    if (coverPoint)
        coverPoint->FlagAsUnoccupied();
    coverPoint = 0;
    aiObject->locomotion.ClearWalkType();
    arrived = 0;
    soldier->StopOverrideLOSPosition();
    coverScript = 0;
    ended = 0;
}

CCoverPoint *CCoverpointBehavior::ChooseCoverPoint(ECoverPointSelectionType type, const ISceneNode *node,
                                                   float range, float engagementRange) {
    CVector3 *target = 0;
    CVector3 threat, origin, position;
    if (node) {
        target = &position;
        node->GetPosition(*target);
    } else if (aiObject->targeting.GetTarget().HasTarget()) {
        threat = aiObject->targeting.GetTarget().GetPosition();
        target = &threat;
    } else {
        CAISoldierObject *actor = aiObject->AsAISoldierObject();
        if (actor && actor->threatEvaluation.HaveThreat()) {
            threat = actor->threatEvaluation.GetPositionOfMostImportantThreat();
            target = &threat;
        }
    }
    origin = aiObject->physics.position;
    origin.z += 0.5f;
    float distanceSquared = range * range;
    float engagementSquared = engagementRange * engagementRange;
    CCoverPoint *chosen;
    if (target)
        chosen = ChooseCoverPointByType(origin, target, type, distanceSquared, engagementSquared, aiObject);
    else
        chosen = GetClosestUsableCoverPoint(origin, distanceSquared, aiObject);
    return chosen;
}

int CCoverpointBehavior::StartCoverPointWalk() {
    aiObject->locomotion.StopWalkByType(PathWalkTypeSpline);
    arrived = 0;
    aiObject->splinePath.StopSplinePathWalk();
    aiObject->areaPathFinding.StopAStarPathWalk();
    coverPoint->GetModifiedPosition(moveTarget);
    aiObject->locomotion.arbitraryPosition = moveTarget;
    CAreaPathNode *node = AIPathFinding::GetClosestPathNode(moveTarget, -1);
    if (!node || !node->ContainsPoint(moveTarget))
        return 0;
    CVector3 start;
    start.Zero();
    CVector3 end;
    coverPoint->GetDirectionVector(end);
    end.x = -end.x;
    end.y = -end.y;
    end.z = -end.z;
    aiObject->locomotion.SetArbitraryWalkMPType((EMovePointType)0);
    int success = 1;
    if (!aiObject->areaPathFinding.SetupAStarPathWalk(start, end, false, AStarDestinationUnknown)) {
        aiObject->locomotion.objectivePosition = aiObject->locomotion.arbitraryPosition;
        success = 0;
    }
    aiObject->areaPathFinding.SetupAStarPathWalkCommit();
    aiObject->locomotion.walkType = 4;
    ((CAnimObject *)soldier->soldierObject)->SetMoveTarget(aiObject->locomotion.GetCurrentObjectivePosition());
    field54 = 0;
    field58 = 0;
    DebugMsg("ID: %d walking to coverpoint at %f, %f, %f\n",
             coverScript->queueIdentity, moveTarget.x, moveTarget.y, moveTarget.z);
    return success;
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float dot = a.x * b.x;
    dot += a.y * b.y;
    dot += a.z * b.z;
    return dot;
}

static inline void Subtract(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

void CCoverpointBehavior::WalkToCoverPoint() {
    CAILocomotion &movement = aiObject->locomotion;
    if (!(g_aigAIFilterGlobalObject.time < movement.updateTime)) {
        movement.updateTime = g_aigAIFilterGlobalObject.time + 0.1f;
        CheckCoverpointUsefulness();
        if (ended) {
            BSObjectTriggerEvent(coverScript, 60, 0, 0, true);
            return;
        }
    }
    aiObject->areaPathFinding.UpdateAStarPathWalk();
    if (!coverPoint)
        return;
    float distance = Distance(aiObject->physics.position, moveTarget);
    CVector3 direction;
    coverPoint->GetDirectionVector(direction);
    CVector3 forward;
    forward = aiObject->physics.axes.axis1;
    CVector3 approach;
    Subtract(approach, moveTarget, aiObject->physics.position);
    float length = sqrtf(approach.LengthSquared());
    if (length != 0.0f)
        approach *= 1.0f / length;
    if (!field54 && MathFunCloseToZero(distance - 1.5f, 0.3f)) {
        if (MathFunCloseToZero(distance - 1.5f - 0.6f, 0.3f)) {
            field54 = 1;
        } else if (!(Dot(approach, direction) <= 0.01f) && !(Dot(forward, approach) <= 0.7071f) &&
                   !(aiObject->areaPathFinding.PathDistance() >= distance * 1.25f)) {
            CVector3 end(moveTarget);
            CVector3 start(aiObject->physics.position);
            end.z += 0.5f;
            start.z += 0.5f;
            if (!CAIFilterGlobal::CheckCollisionLineToEnvironment(
                    start, end, aiObject->GetSceneNode(), 0)) {
                BSObjectTriggerEvent(aiObject->scriptObject, 55, 0, 0, true);
                aiObject->areaPathFinding.FinishPath();
                arrived = 1;
                field54 = 1;
                ForceMoveTargetUpdate();
            }
        }
    }
    if (!field58 && MathFunCloseToZero(distance - 0.8f, 0.2f)) {
        if (MathFunCloseToZero(distance - 0.8f - 0.4f, 0.2f)) {
            field58 = 1;
        } else if (!(Dot(direction, approach) <= 0.01f)) {
            BSObjectTriggerEvent(aiObject->scriptObject, 57, 0, 0, true);
            aiObject->areaPathFinding.FinishPath();
            arrived = 1;
            field58 = 1;
            ForceMoveTargetUpdate();
        }
    }
    if (!arrived && !(distance >= 0.3f) && !(Dot(approach, direction) <= 0.01f)) {
        arrived = 1;
        BSObjectTriggerEvent(aiObject->scriptObject, 54, 0, 0, true);
    }
}

float CCoverpointBehavior::GetAIValueByName(const char *name) {
    if (!strcmp(name, "CoverpointPeek")) {
        switch (coverPoint->GetStyle()) {
        case 1:
            return 0.0f;
        case 2:
            return 1.0f;
        case 3:
            return 2.0f;
        case 4:
            return 3.0f;
        case 5:
            return 4.0f;
        default:
            return 3.0f;
        }
    }
    if (!strcmp(name, "CoverpointDirection")) {
        CVector3 delta, forward, right, position;
        aiObject->GetSceneNode()->GetForward(forward);
        aiObject->GetSceneNode()->GetRightward(right);
        aiObject->GetSceneNode()->GetPosition(position);
        ((TriggerObject *)coverPoint)->GetPosition(delta);
        delta -= position;
        float length = sqrtf(delta.LengthSquared());
        if (length != 0.0f)
            delta *= 1.0f / length;
        float facing = Dot(forward, delta);
        float side = Dot(right, delta);
        // Keep both signed thresholds and the branch order in the executable.
        if (!(side >= 0.7071f))
            return 3.0f;
        if (!(side <= -0.7071f))
            return 2.0f;
        if (!(facing < 0.0f))
            return 0.0f;
        return 1.0f;
    }
    return 0.0f;
}

void CCoverpointBehavior::StopCoverPointWalk() { aiObject->locomotion.walkType = 0; }

void CCoverpointBehavior::ForceMoveTargetUpdate() {
    coverPoint->GetModifiedPosition(moveTarget);
    aiObject->locomotion.objectivePosition = moveTarget;
    ((CAnimObject *)soldier->soldierObject)->SetMoveTarget(aiObject->locomotion.GetCurrentObjectivePosition());
}

CoverPointList g_Coverpoints;
CoverPointList::iterator g_CoverpointsOutOfAreaIterator;
int g_CoverpointsOutOfAreaValid = 0;

void CCoverpointBehavior::ResetCoverpoints() {
    g_Coverpoints.clear();
    g_CoverpointsOutOfAreaValid = 0;
}

int CCoverpointBehavior::RegisterCoverpoint(TriggerObject *trigger) {
    LevelAllocationScope scope("RegisterCoverpoint");
    CCoverPoint *point = (CCoverPoint *)trigger;
    CoverPointList::iterator found;
    found = _STL::find(g_Coverpoints.begin(), g_Coverpoints.end(), point);
    point->InitFlags();
    if (found == g_Coverpoints.end()) {
        g_CoverpointsOutOfAreaValid = 0;
        g_Coverpoints.push_back(point);
        return 1;
    }
    return 0;
}

void CCoverpointBehavior::InvalidateCoverPointByID(int id) {
    if (!g_CoverpointsOutOfAreaValid) {
        g_CoverpointsOutOfAreaIterator = g_Coverpoints.begin();
        g_CoverpointsOutOfAreaValid = 1;
    }
    CoverPointList::iterator it;
    for (it = g_Coverpoints.begin(); it != g_Coverpoints.end(); ++it) {
        CCoverPoint *point = *it;
        if (((TriggerObject *)point)->GetID() == id)
            point->Invalidate();
    }
}

void CCoverpointBehavior::UpdateCoverpointsOutOfArea(const ISceneNode *node) {
    CVector3 origin;
    node->GetPosition(origin);
    if (!g_CoverpointsOutOfAreaValid) {
        g_CoverpointsOutOfAreaIterator = g_Coverpoints.begin();
        g_CoverpointsOutOfAreaValid = 1;
    }
    int count = 4;
    if (g_bInMultiplayerMode || g_bCoopMultiplayer)
        count = 2;
    for (int i = 0; i < count; ++i) {
        if (g_CoverpointsOutOfAreaIterator == g_Coverpoints.end()) {
            g_CoverpointsOutOfAreaIterator = g_Coverpoints.begin();
        } else {
            CCoverPoint *point = *g_CoverpointsOutOfAreaIterator;
            CVector3 position;
            point->FixHeight();
            ((TriggerObject *)point)->GetPosition(position);
            if (!(position.DistanceSquared(origin) <= 10000.0f))
                point->SetOutOfArea(true);
            else
                point->SetOutOfArea(false);
            g_CoverpointsOutOfAreaIterator++;
        }
    }
}

CCoverPoint *GetClosestUsableCoverPoint(const CVector3 &origin, float limit, CAIObject *actor) {
    CVector3 point;
    unsigned char team = actor ? actor->team : 0;
    float best = limit;
    CCoverPoint *chosen = 0;
    CoverPointList::iterator it;
    for (it = g_Coverpoints.begin(); it != g_Coverpoints.end(); ++it) {
        CCoverPoint *cover = *it;
        unsigned char side = cover->Team();
        if (!cover->IsAvailable() || (side && side != team))
            continue;
        cover->GetModifiedPosition(point);
        if (!((CAISoldierObject *)actor)->activityZone.IsPointUsable(point))
            continue;
        if (CAIAreaPathFinding::WhichNetwork(point) != CAIAreaPathFinding::WhichNetwork(origin))
            continue;
        float distance = point.DistanceSquaredXY(origin);
        if (!(distance >= best) && !cover->IsBlocked(point)) {
            best = distance;
            chosen = cover;
        }
    }
    return chosen;
}

static inline void Direction(CVector3 &delta, const CVector3 &to, const CVector3 &origin) {
    delta.x = to.x - origin.x;
    delta.y = to.y - origin.y;
    delta.z = to.z - origin.z;
    float length = sqrtf(delta.LengthSquared());
    if (length != 0.0f)
        delta *= 1.0f / length;
}

CCoverPoint *ChooseCoverPointByType(const CVector3 &origin, const CVector3 *target,
                                   ECoverPointSelectionType type, float limit,
                                   float range, CAIObject *actor) {
    float best = 0.0f;
    CVector3 point, direction, approach;
    unsigned char team = actor ? actor->team : 0;
    float separation = target->DistanceSquared(origin);
    if (!(separation >= 25.0f))
        return 0;
    Direction(direction, *target, origin);
    best = limit;
    CCoverPoint *chosen = 0;
    CoverPointList::iterator it;
    for (it = g_Coverpoints.begin(); it != g_Coverpoints.end(); ++it) {
        CCoverPoint *cover = *it;
        unsigned char side = cover->Team();
        if (!cover->IsAvailable() || (side && side != team))
            continue;
        cover->GetModifiedPosition(point);
        if (!((CAISoldierObject *)actor)->activityZone.IsPointUsable(point))
            continue;
        float toTarget = target->DistanceSquared(point);
        if (toTarget >= range)
            continue;
        float distance = origin.DistanceSquared(point);
        if (distance >= best || distance >= toTarget || cover->IsBlocked(point))
            continue;
        const CVector3 &destination = point;
        approach.x = destination.x - origin.x;
        approach.y = point.y - origin.y;
        approach.z = destination.z - origin.z;
        float length = sqrtf(approach.LengthSquared());
        if (length != 0.0f)
            approach *= 1.0f / length;
        float dot = Dot(direction, approach);
        const float threshold = 0.38f;
        int match;
        switch (type) {
        // The first case repeats the distance test with the operands reversed.
        case CoverSelection0:
            match = 0;
            if (!(dot <= threshold) && !(toTarget >= distance))
                match = distance < separation;
            break;
        case CoverSelection1:
            match = 0;
            if (!(dot <= threshold) && !(distance >= toTarget))
                match = distance < separation;
            break;
        case CoverSelection2:
            match = 0;
            if (!(__builtin_fabsf(dot) >= threshold) && !(distance >= toTarget))
                match = separation < distance;
            break;
        case CoverSelection3:
            match = 0;
            if (!(__builtin_fabsf(dot) >= threshold) && !(distance >= toTarget))
                match = distance < separation;
            break;
        case CoverSelection5:
            match = 0;
            if (!(dot >= -threshold) && !(distance >= toTarget))
                match = distance < separation;
            break;
        case CoverSelection4:
            match = 0;
            if (!(dot >= -threshold) && !(distance >= toTarget))
                match = separation < distance;
            break;
        case CoverSelection6:
            match = 1;
            break;
        default:
            match = 0;
            break;
        }
        if (match) {
            int usable = target ? cover->ProvidesCover(point, target, actor) : 1;
            if (usable) {
                best = distance;
                chosen = cover;
            }
        }
    }
    return chosen;
}
