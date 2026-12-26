// AI-assisted reconstruction from GR8E69: AI soldiers choose, claim and leave mounted machine guns, and the
// registries of guns and their feeders. Function, map and tag names come from the symbol table, member names are
// inferred. See docs/Behaviors.md and docs/research/mounted-ai.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "AIBehavior.h"
#include "ScriptTimers.h"
#include "TriggerObject.h"
#include "ScriptRuntime.h"
#include "AIFilterGlobal.h"
#include "SceneNode.h"
#include "CMatrix.h"

extern "C" {
float sqrtf(float);
float cosf(float);
const char *DWI_getallocid();
void DWI_setallocid(const char *);
}
extern int g_NumPlayers;
extern int g_pNumTriggers;
extern TriggerObject g_pTriggerObjects[];

// The highest bid for a gun and who made it.
struct MMGBidInfo {
    float bid;
    CAIObject *bidder;
    MMGBidInfo() : bid(0.0f), bidder(0) {}
};
typedef _STL::map<TriggerObject *, MMGBidInfo *> BidInfoMap;
typedef _STL::map<int, BSObject *> FeederMap;
typedef _STL::map<int, CStaticObject *> GunMap;
static BidInfoMap g_MMGBidInfoMap;
static FeederMap g_MMGFeederMap;
static GunMap g_guns;

void BidOnMMG(TriggerObject *, CAIObject *, float);
float CalculateHeuristicForMMG(TriggerObject *, CAIObject *);

CMountedMachineGunBehavior::CMountedMachineGunBehavior()
    : behaviorStyle((EAIHighLevelState)4), heuristicScore(0.0f), gunScript(0), bidTrigger(0), arrived(0), stopping(0), forced(0),
      cantReach(0), retryTime(0.0f), field3c(0.0f), hitFromBehind(0), field44(0) {}

CMountedMachineGunBehavior::~CMountedMachineGunBehavior() {
    if (bidTrigger) {
        BidOnMMG(bidTrigger, aiObject, 0.0f);
        bidTrigger = 0;
    }
}

float CMountedMachineGunBehavior::GetCurrentHeuristicScore() { return heuristicScore; }
int CMountedMachineGunBehavior::GetHeuristicUpdateFrequency() { return gunScript ? 1 : 60; }

int CMountedMachineGunBehavior::UpdateHeuristicScore() {
    if ((cantReach || hitFromBehind) && !(retryTime >= g_aigAIFilterGlobalObject.time))
        hitFromBehind = cantReach = 0;
    if (field44 && !(field3c >= g_aigAIFilterGlobalObject.time))
        field44 = 0;

    float score;
    if (cantReach || hitFromBehind || field44) {
        score = 0.0f;
    } else {
        TriggerObject *trigger;
        if (gunScript)
            trigger = gunScript->nativeObject;
        else
            trigger = ChooseMMGPoint();
        if (trigger) {
            if (forced)
                score = 100.0f;
            else if (DoIOwnMMG(trigger))
                score = ShouldILeaveMMG(aiObject) ? 0.0f : 75.0f;
            else if (!DoIOwnMMG(trigger) && IsMGUsed(trigger))
                score = 0.0f;
            else
                score = CalculateHeuristicForMMG(trigger, aiObject);
        } else {
            score = 0.0f;
        }
        if (bidTrigger) {
            BidOnMMG(bidTrigger, aiObject, 0.0f);
            bidTrigger = 0;
        }
        if (trigger) {
            if (forced) {
                BidOnMMG(trigger, aiObject, 100.0f);
                bidTrigger = trigger;
            } else {
                float bid = CalculateHeuristicForMMG(trigger, aiObject);
                CBehavior *best = aiObject->FindBestBehavior();
                if (!best || best == this || (best && !(best->GetCurrentHeuristicScore() >= bid))) {
                    BidOnMMG(trigger, aiObject, bid);
                    bidTrigger = trigger;
                }
            }
        }
    }
    int changed = 0;
    if (heuristicScore == 0.0f ? score != 0.0f : score == 0.0f)
        changed = 1;
    heuristicScore = score;
    return changed;
}

bool CanClaimMMG(TriggerObject *, CAIObject *);

int CMountedMachineGunBehavior::StartBehavior() {
    BSObject *actor = aiObject->filter->GetScriptObject();
    if (aiObject->highLevelState == 4)
        SetBehaviorStyle((EAIHighLevelState)4);
    else
        SetBehaviorStyle((EAIHighLevelState)3);
    if (!gunScript) {
        TriggerObject *trigger = ChooseMMGPoint();
        if (!trigger || IsMGUsed(trigger) || !CanClaimMMG(trigger, aiObject)) {
            heuristicScore = 0.0f;
            return 0;
        }
        gunScript = trigger->scriptObject;
        gunLink = trigger->GetInt("MMGLink");
        ISceneNode *gun = (ISceneNode *)GetGunByLinkCode(gunLink);
        BSObject *script = (BSObject *)gun->GetScriptObject();
        maxHorizontalAngle = script->nativeObject->GetFloat("MaxHorizontalAngle");
        if (!(maxHorizontalAngle <= 45.0f))
            maxHorizontalAngle = 45.0f;
        maxHorizontalAngle *= 0.01745329425f;
        MarkMGAsUsed(trigger, true);
    }
    field44 = hitFromBehind = forced = 0;
    BSObjectTriggerEvent(gunScript, 269, (void *)behaviorStyle, actor, true);
    BSObjectTriggerEvent(actor, 336, 0, gunScript, true);
    return 1;
}

void CMountedMachineGunBehavior::StopBehavior(bool immediate) {
    BSObject *script = gunScript;
    if (script) {
        if (immediate)
            BSObjectTriggerEvent(script, 271, (void *)behaviorStyle, aiObject->filter->GetScriptObject(), true);
        else {
            BSObjectTriggerEvent(script, 270, (void *)behaviorStyle, aiObject->filter->GetScriptObject(), true);
            stopping = 1;
        }
    }
}

void CMountedMachineGunBehavior::ReleaseResources() {
    if (aiObject->GetNextBehaviorType() != 3 && gunScript) {
        MarkMGAsUsed(gunScript->nativeObject, false);
        gunScript = 0;
        arrived = 0;
    }
    stopping = 0;
}

void CMountedMachineGunBehavior::SetBehaviorStyle(EAIHighLevelState style) { behaviorStyle = style; }

int CMountedMachineGunBehavior::DoIOwnMMG(TriggerObject *trigger) {
    if (gunScript) {
        if (gunScript->nativeObject == trigger)
            return 1;
    }
    return 0;
}

// Saves and restores the allocator's tag around a scope; the class name is inferred.
class DwiAllocIdScope {
  public:
    DwiAllocIdScope(const char *id) {
        saved = DWI_getallocid();
        DWI_setallocid(id);
    }
    ~DwiAllocIdScope() { DWI_setallocid(saved); }
    const char *saved;
};

float GetBestBid(TriggerObject *trigger) {
    BidInfoMap::iterator it(0);
    it = g_MMGBidInfoMap.find(trigger);
    return (*it).second->bid;
}

CAIObject *GetBestBidder(TriggerObject *trigger) {
    BidInfoMap::iterator it(0);
    it = g_MMGBidInfoMap.find(trigger);
    return (*it).second->bidder;
}

bool CanClaimMMG(TriggerObject *trigger, CAIObject *object) {
    if (GetBestBidder(trigger) == object)
        return true;
    float best = GetBestBid(trigger);
    return CalculateHeuristicForMMG(trigger, object) > best;
}

void BidOnMMG(TriggerObject *trigger, CAIObject *object, float bid) {
    if (trigger && object) {
        BidInfoMap::iterator it(0);
        it = g_MMGBidInfoMap.find(trigger);
        MMGBidInfo *info = (*it).second;
        if (!(bid <= info->bid)) {
            info->bidder = object;
        } else if (info->bidder != object) {
            return;
        }
        info->bid = bid;
    }
}

float CalculateHeuristicForMMG(TriggerObject *trigger, CAIObject *object) {
    CVector3 position;
    trigger->GetPosition(position);
    float score = 0.0f;
    float distance = object->physics.position.Distance(position);
    if (distance > 25.0f)
        return score;
    if (!(distance <= 4.0f)) {
        CVector3 gun;
        trigger->GetPosition(gun);
        CAreaPathNode *node = AIPathFinding::GetClosestPathNode(gun, -1);
        if (node && node->ContainsPoint(gun))
            score = (25.0f - distance) * 1.76f + 31.0f;
    } else {
        score = 75.0f;
    }
    return score;
}

static inline void Normalize(CVector3 &vector) {
    float length = sqrtf(vector.LengthSquared());
    if (length != 0.0f)
        vector *= 1.0f / length;
}

static inline void Direction(CVector3 &direction, const CVector3 &to, const CVector3 &from) {
    direction.x = to.x - from.x;
    direction.y = to.y - from.y;
    direction.z = to.z - from.z;
    Normalize(direction);
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float dot = a.x * b.x + a.y * b.y;
    dot += a.z * b.z;
    return dot;
}

static inline float GunDistance(CAIObject *object, const CVector3 &position) {
    return object->physics.position.Distance(position);
}

// The direction a gun's trigger faces. Inferred helper: both callers contain this code.
static inline void GetFront(CVector3 &front, TriggerObject *trigger) {
    CMatrix matrix;
    trigger->GetMatrix(matrix);
    front = matrix.GetFront();
}

TriggerObject *CMountedMachineGunBehavior::ChooseMMGPoint() {
    BidInfoMap::iterator it(0);
    CAITarget target = aiObject->targeting.GetTarget();
    TriggerObject *chosen = 0;
    float closest = 25.0f;
    for (it = g_MMGBidInfoMap.begin(); it != g_MMGBidInfoMap.end(); it++) {
        TriggerObject *trigger = (*it).first;
        CVector3 position;
        trigger->GetPosition(position);
        if (!forced) {
            if (!CanClaimMMG(trigger, aiObject))
                continue;
            if (!((CAISoldierObject *)aiObject)->activityZone.IsPointUsable(position))
                continue;
            if (aiObject->IsValidTargetTeam(trigger->GetInt("Team")))
                continue;
            CVector3 forward;
            GetFront(forward, trigger);
            Normalize(forward);
            if (target.HasTarget()) {
                CVector3 direction;
                Direction(direction, target.GetPosition(), position);
                if (Dot(direction, forward) < 0.866f)
                    continue;
            }
            int blocked = 0;
            for (CAIObject *other = CAIObject::GetGlobalListStart(); other; other = other->nextGlobal) {
                if (other == aiObject || (other->team && other->team == aiObject->team))
                    continue;
                if (position.Distance(other->physics.position) < 5.0f) {
                    blocked = 1;
                    break;
                }
            }
            if (blocked)
                continue;
        }
        float distance = GunDistance(aiObject, position);
        if (!(distance <= 2.0f) && !AIPathFinding::IsPointOnNetwork(position))
            continue;
        if (!(distance >= closest)) {
            chosen = trigger;
            closest = distance;
        }
    }
    return chosen;
}

int CMountedMachineGunBehavior::ShouldILeaveMMG(CAIObject *object) {
    CAITarget target = object->targeting.GetTarget();
    if (!CanClaimMMG(gunScript->nativeObject, object) || hitFromBehind)
        return 1;
    CVector3 forward;
    GetFront(forward, gunScript->nativeObject);
    Normalize(forward);
    CVector3 position;
    gunScript->nativeObject->GetPosition(position);
    if (target.HasTarget()) {
        CVector3 direction;
        Direction(direction, target.GetPosition(), position);
        float angle = maxHorizontalAngle + 0.2617994249f;
        if (Dot(direction, forward) < cosf(maxHorizontalAngle)) {
            field3c = 0.0f;
            field44 = 0;
            return 1;
        }
        if (!(Dot(direction, forward) >= cosf(angle))) {
            if (field44) {
                if (!(field3c <= g_aigAIFilterGlobalObject.time))
                    return 1;
            } else {
                field44 = 1;
                field3c = g_aigAIFilterGlobalObject.time + 4.0f;
            }
        }
    }
    if (aiObject->IsValidTargetTeam(1)) {
        for (int i = 0; i < g_NumPlayers; ++i) {
            ISceneNode *player = (ISceneNode *)g_scene.GetPlayer(i);
            CVector3 point;
            player->GetPosition(point);
            CVector3 direction;
            direction.x = point.x - position.x;
            direction.y = point.y - position.y;
            direction.z = point.z - position.z;
            // GR8E69 tests the player position here, then normalizes the offset.
            if (!(sqrtf(point.LengthSquared()) >= 5.0f)) {
                Normalize(direction);
                float angle = maxHorizontalAngle + 0.7853982449f;
                if (Dot(direction, forward) < cosf(maxHorizontalAngle)) {
                    field3c = 0.0f;
                    field44 = 0;
                    return 1;
                }
                if (!(Dot(direction, forward) >= cosf(angle))) {
                    if (field44) {
                        if (!(field3c <= g_aigAIFilterGlobalObject.time))
                            return 1;
                    } else {
                        field44 = 1;
                        field3c = g_aigAIFilterGlobalObject.time + 4.0f;
                    }
                }
            }
        }
    }
    return 0;
}

void CMountedMachineGunBehavior::RegisterGun(int linkCode, CStaticObject *gun) {
    DwiAllocIdScope scope("RegisterGun");
    _STL::map<int, CStaticObject *>::iterator found(0);
    found = g_guns.find(linkCode);
    g_guns[linkCode] = gun;
}

void CMountedMachineGunBehavior::DeregisterGun(int linkCode) {
    _STL::map<int, CStaticObject *>::iterator found(0);
    found = g_guns.find(linkCode);
    if (found != g_guns.end())
        g_guns.erase(found);
}

void CMountedMachineGunBehavior::DeregisterAllGuns() { g_guns.clear(); }

CStaticObject *CMountedMachineGunBehavior::GetGunByLinkCode(int linkCode) {
    _STL::map<int, CStaticObject *>::iterator found(0);
    found = g_guns.find(linkCode);
    return found == g_guns.end() ? 0 : (*found).second;
}

int CMountedMachineGunBehavior::GetCapabilities(ECapability capability) {
    switch ((int)capability) {
    case 1:
    case 5:
        return 1;
    case 2:
    case 3:
    case 6:
        if (arrived)
            return 1;
        return 0;
    case 7:
        return !arrived;
    default:
        return 0;
    }
}

void CMountedMachineGunBehavior::Arrived() { arrived = 1; }

void CMountedMachineGunBehavior::CantReachMMG() {
    cantReach = 1;
    heuristicScore = 0.0f;
    retryTime = g_aigAIFilterGlobalObject.time + 5.0f;
    BSObjectTriggerEvent(aiObject->scriptObject, 268, 0, 0, true);
}

void CMountedMachineGunBehavior::HitFromBehind() {
    hitFromBehind = 1;
    heuristicScore = 0.0f;
    retryTime = g_aigAIFilterGlobalObject.time + 5.0f;
    BSObjectTriggerEvent(aiObject->scriptObject, 268, 0, 0, true);
}

void CMountedMachineGunBehavior::ForceToMMG() { forced = 1; }

void CMountedMachineGunBehavior::RegisterMMGTriggers() {
    DwiAllocIdScope scope("RegisterMMGTriggers");
    for (TriggerObject *trigger = g_pTriggerObjects; trigger != g_pTriggerObjects + g_pNumTriggers; trigger++) {
        if (trigger->flagBits & 0x10000000) {
            MMGBidInfo *info = new ("source/ai_core/AI_side/MountedMachineGunBehavior.cpp:773") MMGBidInfo;
            g_MMGBidInfoMap[trigger] = info;
        }
    }
}

void CMountedMachineGunBehavior::DeregisterMMGTriggers() {
    BidInfoMap::iterator it(0);
    for (it = g_MMGBidInfoMap.begin(); it != g_MMGBidInfoMap.end(); ++it)
        delete (*it).second;
    g_MMGBidInfoMap.clear();
}

void CMountedMachineGunBehavior::RegisterFeeder(int linkCode, BSObject *feeder) {
    DwiAllocIdScope scope("RegisterFeeder");
    _STL::map<int, BSObject *>::iterator found(0);
    found = g_MMGFeederMap.find(linkCode);
    g_MMGFeederMap[linkCode] = feeder;
}

void CMountedMachineGunBehavior::DeregisterAllFeeders() { g_MMGFeederMap.clear(); }

int CMountedMachineGunBehavior::GetFeederByLinkCode(int linkCode) {
    _STL::map<int, BSObject *>::iterator found(0);
    found = g_MMGFeederMap.find(linkCode);
    return found == g_MMGFeederMap.end() ? 0 : (int)(*found).second;
}

void CMountedMachineGunBehavior::ForceToMMGFeeder() {
    BidInfoMap::iterator it(0);
    float closest = 25.0f;
    BSObject *nearest = 0;
    for (it = g_MMGBidInfoMap.begin(); it != g_MMGBidInfoMap.end(); it++) {
        TriggerObject *trigger = (*it).first;
        CVector3 position;
        trigger->GetPosition(position);
        float distance = aiObject->physics.position.Distance(position);
        if (!(distance >= closest)) {
            nearest = trigger->scriptObject;
            closest = distance;
        }
    }
    if (nearest)
        BSObjectTriggerEvent(nearest, 348, aiObject->filter->GetScriptObject(), 0, true);
}
