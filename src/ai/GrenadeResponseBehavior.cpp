// AI-assisted reconstruction from GR8E69: how AI soldiers answer a live grenade: catch it, throw it back or run.
// Method names come from the symbol table, member names are inferred. See docs/Behaviors.md and docs/Bullets.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "ScriptTimers.h"
#include "AIBehavior.h"
#include "DwiList.h"
#include "GrenadeResponse.h"
#include "SceneObjects.h"
#include "Weapon.h"
#include "ScriptStartup.h"
#include "Bullet.h"
#include "AITargeting.h"
#include "BSGameObject.h"

static inline void SetGrenadeHandled(CThrownBullet *bullet, bool handled) {
    bullet->beingHandled = handled;
}

struct GrenadeResponseArgs {
    BSObject *object;
    CThrownBullet *grenade;
    int nearby;
};

struct ActiveGrenade {
    int field00;
    CThrownBullet *grenade;
    CSoldierObject *soldier;
    int event;
    GrenadeResponseArgs args; // Filled only after UpdateGrenade selects a soldier.
    ActiveGrenade() : field00(0), grenade(0), soldier(0), event(-1) {}
};
typedef char ActiveGrenadeSize[sizeof(ActiveGrenade) == 28 ? 1 : -1];

typedef dwi::list<ActiveGrenade> ActiveGrenades;
typedef dwi::list<CGrenadeResponseBehavior *> RespondingAIs;

static ActiveGrenades g_ActiveGrenades;
static RespondingAIs g_RespondingAIs;
static const char *g_runaway_script = "GrenadeResponseRunaway";
static const char *g_respond_script = "GrenadeResponse";

static inline RespondingAIs::iterator FindResponse(RespondingAIs::iterator first, RespondingAIs::iterator last,
                                                  CGrenadeResponseBehavior *const &response) {
    RespondingAIs::iterator it = first;
    while (it != last) {
        if (*it == response)
            break;
        ++it;
    }
    return it;
}

void RemoveActiveResponse(CGrenadeResponseBehavior *response) {
    RespondingAIs::iterator it(0);
    it = FindResponse(g_RespondingAIs.begin(), g_RespondingAIs.end(), response);
    // The caller must have registered the response. There is no end check here.
    g_RespondingAIs.erase(it);
}

void CGrenadeResponseBehavior::Initialize() {
    g_ActiveGrenades.reserve(20);
    g_ActiveGrenades.clear();
    g_RespondingAIs.reserve(15);
    g_RespondingAIs.clear();
}

void CGrenadeResponseBehavior::Shutdown() {
    dwi::ResetList(g_ActiveGrenades);
    dwi::ResetList(g_RespondingAIs);
}

CGrenadeResponseBehavior::CGrenadeResponseBehavior() {
    heuristicScore = 0.0f;
    responseEvent = -1;
    finished = 1;
    soldier = 0;
    responseScript = 0;
    grenade = 0;
    caught = 0;
    g_RespondingAIs.push_back(this);
}

CGrenadeResponseBehavior::~CGrenadeResponseBehavior() {
    RemoveActiveResponse(this);
    ActiveGrenades::iterator it;
    for (it = g_ActiveGrenades.begin(); it != g_ActiveGrenades.end(); ++it) {
        if ((*it).soldier == soldier) {
            (*it).soldier = 0;
            (*it).event = -1;
            SetGrenadeHandled((*it).grenade, false);
            break;
        }
    }
    if (responseScript) {
        DestroyBSObject(responseScript);
        responseScript = 0;
    }
}

float CGrenadeResponseBehavior::GetCurrentHeuristicScore() { return heuristicScore; }
int CGrenadeResponseBehavior::GetHeuristicUpdateFrequency() { return 1; }

int CGrenadeResponseBehavior::UpdateHeuristicScore() {
    if (!soldier)
        soldier = aiObject->GetSceneNode()->AsSoldierObject();

    float closest = 100000.0f;
    int found = 0;
    int assigned = 0;
    ActiveGrenades::iterator nearIt(0), assignedIt(0), it;
    for (it = g_ActiveGrenades.begin(); it != g_ActiveGrenades.end(); ++it) {
        if ((*it).soldier == soldier) {
            assignedIt = it;
            assigned = 1;
            break;
        }
        if (IsStoppedOnGround(soldier, (*it).grenade) && InDanger(soldier, (*it).grenade)) {
            float d = DistanceSquaredToGrenade(soldier, (*it).grenade);
            if (!found || !(d >= closest)) {
                closest = d;
                found = 1;
                nearIt = it;
            }
        }
    }
    int changed = 0;
    if (!(heuristicScore <= 0.0f) && responseScript) {
        if (finished) {
            heuristicScore = 0.0f;
            changed = 1;
        } else if (responseEvent == 176 && !found) {
            heuristicScore = 0.0f;
            changed = 1;
        }
    } else if (soldier && soldier->GetCurrentWeapon() && soldier->GetCurrentWeapon()->SupportsGrenadeResponseBehavior()) {
        if (assigned) {
            responseEvent = (*assignedIt).event;
            grenade = (*assignedIt).grenade;
            args = &(*assignedIt).args;
            if (!(heuristicScore >= 95.0f))
                changed = 1;
            heuristicScore = 95.0f;
        } else if (found && !(closest >= 144.0f)) {
            responseEvent = 176;
            grenade = (*nearIt).grenade;
            args = &(*nearIt).args;
            if (!(heuristicScore >= 95.0f))
                changed = 1;
            heuristicScore = 95.0f;
        } else if (responseScript) {
            changed = 1;
        }
    }
    return changed;
}

int CGrenadeResponseBehavior::StartBehavior() {
    caught = 0;
    if (heuristicScore <= 0.0f)
        return 0;
    if (!g_scene.IsNodeInScene(grenade)) {
        grenade = 0;
        responseEvent = -1;
        heuristicScore = 0.0f;
        args = 0;
        return 0;
    }
    if (responseEvent == 176) {
        CreateBSObject(g_runaway_script, &responseScript, 0, 0, 0);
        finished = 0;
        BSObjectTriggerEvent(aiObject->scriptObject, 336, 0, responseScript, true);
        BSObjectTriggerEvent(responseScript, 41, 0, 0, true);
        BSObjectTriggerEvent(responseScript, 269, grenade, aiObject->scriptObject, true);
    } else {
        if (args->object && (!args->object->gameObject.Get() || !args->object->gameObject->GetSceneNode()))
            args->object = 0;
        CreateBSObject(g_respond_script, &responseScript, 0, 0, 0);
        finished = 0;
        BSObjectTriggerEvent(aiObject->scriptObject, 336, 0, responseScript, true);
        BSObjectTriggerEvent(responseScript, 41, 0, 0, true);
        BSObjectTriggerEvent(responseScript, 269, 0, aiObject->scriptObject, true);
        BSObjectTriggerEvent(responseScript, responseEvent, args, aiObject->scriptObject, true);
    }
    return 1;
}

void CGrenadeResponseBehavior::StopBehavior(bool immediate) {
    if (responseScript) {
        if (immediate)
            BSObjectTriggerEvent(responseScript, 271, 0, aiObject->scriptObject, true);
        else
            BSObjectTriggerEvent(responseScript, 270, 0, aiObject->scriptObject, true);
    }
}

int CGrenadeResponseBehavior::GetCapabilities(ECapability capability) { return capability == Capability1; }

void CGrenadeResponseBehavior::ReleaseResources() {
    DestroyBSObject(responseScript);
    responseScript = 0;
}

void CGrenadeResponseBehavior::FinishedResponse(CThrownBullet *bullet) {
    if (bullet) {
        ActiveGrenades::iterator it;
        for (it = g_ActiveGrenades.begin(); it != g_ActiveGrenades.end(); ++it) {
            if ((*it).grenade == bullet && (*it).soldier == soldier) {
                (*it).soldier = 0;
                (*it).event = -1;
                SetGrenadeHandled((*it).grenade, false);
            }
        }
    }
    finished = 1;
    heuristicScore = 0.0f;
    grenade = 0;
    caught = 0;
    BSObjectTriggerEvent(aiObject->scriptObject, 268, 0, 0, true);
}

void CGrenadeResponseBehavior::GrenadeAlive(CThrownBullet *bullet) {
    ActiveGrenade record;
    record.grenade = bullet;
    record.field00 = 0;
    record.soldier = 0;
    if (g_ActiveGrenades.count < g_ActiveGrenades.capacity)
        g_ActiveGrenades.push_back(record);
}

void DebugMsg(const char *, ...);

struct GrenadeResponseScriptView {
    unsigned char unknown00[0x88];
    CThrownBullet *grenade;
};

void CGrenadeResponseBehavior::GrenadeDestroyed(CThrownBullet *bullet) {
    DebugMsg("Grenade destroyed %p\n", bullet);
    RespondingAIs::iterator it;
    for (it = g_RespondingAIs.begin(); it != g_RespondingAIs.end(); ++it) {
        CGrenadeResponseBehavior *response = *it;
        if (response->grenade != bullet)
            continue;
        GrenadeResponseScriptView *data = (GrenadeResponseScriptView *)
            response->aiObject->scriptObject->gameObject->GetScriptData();
        if (data->grenade == bullet)
            data->grenade = 0;
        if (!response->caught) {
            if (response->responseScript)
                BSObjectTriggerEvent(response->responseScript, 433, 0, 0, true);
            else
                response->heuristicScore = 0.0f;
            BSObjectTriggerEvent(response->aiObject->scriptObject, 268, 0, 0, true);
        }
        response->grenade = 0;
    }
    ActiveGrenades::iterator active;
    for (active = g_ActiveGrenades.begin(); active != g_ActiveGrenades.end(); ++active) {
        if ((*active).grenade == bullet) {
            g_ActiveGrenades.erase(active);
            break;
        }
    }
}

int CGrenadeResponseBehavior::IsBeingHandled(CThrownBullet *bullet) {
    ActiveGrenades::iterator it;
    for (it = g_ActiveGrenades.begin(); it != g_ActiveGrenades.end(); ++it) {
        if ((*it).grenade == bullet) {
            if ((*it).soldier)
                return 1;
            return 0;
        }
    }
    return 0;
}

extern "C" float sqrtf(float);

static inline void SetDiff(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}
static inline float Dot(const CVector3 &a, const CVector3 &b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

CVector3 GetVectorToGrenade(CSoldierObject *soldier, const CThrownBullet *grenade) {
    CVector3 position;
    ((ISceneNode *)soldier)->GetPosition(position);
    CVector3 grenadePosition;
    grenade->GetPosition(grenadePosition);
    SetDiff(position, grenadePosition, position);
    return position;
}

bool IsAlive(CSoldierObject *soldier) {
    if (((ISceneNode *)soldier)->GetAIObject()->GetAIStatusVar((aistatus_var)0) <= 0)
        return false;
    return true;
}

bool IsCatchable(CSoldierObject *soldier, CThrownBullet *, const CVector3 &delta, float) {
    if (delta.z <= 1.3f || delta.z >= 1.9f)
        return false;
    CVector3 facing;
    ((ISceneNode *)soldier)->GetForward(facing);
    float projection = Dot(facing, delta);
    if (projection >= 1.0f || projection <= 0.0f)
        return false;
    float low = -0.1f, high = 0.5f;
    if (soldier->GetCurrentWeapon() && soldier->GetCurrentWeapon()->properties->field_62) {
        low = -0.3f;
        high = 0.2f;
    }
    ((ISceneNode *)soldier)->GetRightward(facing);
    projection = Dot(facing, delta);
    if (!(projection >= high) && projection > low)
        return true;
    return false;
}

bool IsStoppedOnGround(CSoldierObject *soldier, const CThrownBullet *grenade) {
    CVector3 delta = GetVectorToGrenade(soldier, grenade);
    return IsStoppedOnGround(delta, sqrtf(grenade->velocity.LengthSquared()));
}

bool IsStoppedOnGround(const CVector3 &delta, float speed) {
    bool result = false;
    if (!(delta.z >= 0.09f))
        result = speed < 0.06f;
    return result;
}

float DistanceSquaredToGrenade(CSoldierObject *soldier, CThrownBullet *grenade) {
    return GetVectorToGrenade(soldier, grenade).LengthSquaredXY();
}

bool InDanger(CSoldierObject *soldier, CThrownBullet *grenade) {
    return DistanceSquaredToGrenade(soldier, grenade) < 36.0f;
}

extern void *g_pGermanList;

void CGrenadeResponseBehavior::UpdateGrenade(CThrownBullet *bullet) {
    ActiveGrenades::iterator it;
    for (it = g_ActiveGrenades.begin(); it != g_ActiveGrenades.end(); ++it) {
        if ((*it).grenade == bullet)
            break;
    }
    // The caller must have registered the bullet before a response can be assigned.
    CVector3 delta, position;
    BSGO_Basic *best = 0;
    float closest = 0.0f;
    bullet->GetPosition(position);
    if (bullet->beingHandled)
        return;
    for (BSGO_Basic *object = (BSGO_Basic *)g_pGermanList; object; object = object->next) {
        CSoldierObject *candidate = object->GetSceneNode()->AsSoldierObject();
        if (bullet->GetFiredBy() == (ISceneNode *)candidate || !IsAlive(candidate))
            continue;
        delta = GetVectorToGrenade(candidate, bullet);
        float speed = sqrtf(bullet->velocity.LengthSquared());
        if (IsCatchable(candidate, bullet, delta, speed)) {
            bullet->beingHandled = 1;
            best = object;
            (*it).event = 165;
            break;
        }
        if (IsStoppedOnGround(delta, speed) && AIPathFinding::IsPointOnNetwork(position)) {
            float distance = delta.LengthSquaredXY();
            if (!(distance >= 9.0f)) {
                if (!best || !(distance >= closest)) {
                    SetGrenadeHandled(bullet, true);
                    best = object;
                    closest = distance;
                    (*it).event = 174;
                }
            } else if (!(distance >= 36.0f) && (!best || !(distance >= closest))) {
                SetGrenadeHandled(bullet, true);
                best = object;
                closest = distance;
                (*it).event = 175;
            }
        }
    }
    if (best) {
        (*it).soldier = best->GetSceneNode()->AsSoldierObject();
        GrenadeResponseArgs data;
        if (bullet->GetFiredBy())
            data.object = (BSObject *)bullet->GetFiredBy()->GetScriptObject();
        else
            data.object = 0;
        data.grenade = bullet;
        data.nearby = 0;
        CAIObject *ai = best->GetSceneNode()->GetAIObject();
        for (BSGO_Basic *object = (BSGO_Basic *)g_pGermanList; object; object = object->next) {
            CSoldierObject *candidate = object->GetSceneNode()->AsSoldierObject();
            ISceneNode *node = (ISceneNode *)candidate;
            if (bullet->GetFiredBy() != node && object != best &&
                node->GetAIObject()->GetAIStatusVar((aistatus_var)0) > 0 &&
                InDanger(candidate, bullet) && !ai->IsValidTargetTeam(node->GetAIObject()->team))
                data.nearby++;
        }
        (*it).args = data;
    }
}
