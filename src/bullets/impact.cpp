// AI-assisted reconstruction from GR8E69; see docs/Bullets.md. A melee blow: it picks the closest node in its sphere that
// lies ahead of the attacker with nothing in between, and sends that node a hit event.
#include "profile.h"
#include "DwiContainers.h"
#include <map>
#include "Sphere.h"
#include "GameObjects.h"
#include "CRC.h"
#include "Impact.h"
#include "Camera.h"
#include "CameraShake.h"
#include "CDBObject.h"
#include "Fiber.h"
#include "GameSettings.h"
#include "HitByBulletInfo.h"
#include "ScriptRuntime.h"
#include "ScriptTimers.h"
#include "Shell.h"
#include "SoundEventInit.h"
#include "Weapon.h"
#include "WorldObject.h"

inline ProjImpactSoundEvent::ProjImpactSoundEvent() : field_3c(1) {}

extern "C" float sqrtf(float);
extern int g_bInMultiplayerMode;
extern int g_bTeamDM;
extern int g_bCoopMultiplayer;
void *BSEventGetEventMemoryBlock(unsigned int);
unsigned short GetAzimuth(const CVector3 &, const CPlayerObject *);

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float sum = a.x * b.x + a.y * b.y;
    sum += a.z * b.z;
    return sum;
}

static inline void Feedback(CPlayerObject *player) {
    g_inputMgr.SetFeedback(((IMovingSceneNode *)player)->GetPlayerIndex(), 12, 0, 1.0f, 0.1f);
}

static inline void SetType(ProjImpactSoundEvent &event, int type) { event.field_3c = type; }
static inline void SetSurface(ProjImpactSoundEvent &event, int surface) { event.field_2c = surface; }
static inline void SetDistance(ProjImpactSoundEvent &event, float distance) { event.field_28 = distance; }

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void Difference(CVector3 &v, const CVector3 &to, const CVector3 &from) {
    v.x = to.x - from.x;
    v.y = to.y - from.y;
    v.z = to.z - from.z;
}

CImpact::~CImpact() {}

int CImpact::DamageClosestObject() {
    BS_STRUCT_HitByBulletInfo_struct *info = (BS_STRUCT_HitByBulletInfo_struct *)BSEventGetEventMemoryBlock(32);
    CVector3 offset, forward;
    closest->GetForward(forward);
    closest->GetPosition(offset);
    offset -= sphere.GetCenter();
    info->bulletType = 25;
    if (source)
        info->source = (BSObject *)source->GetScriptObject();
    else
        info->source = 0;
    if (!(Dot(forward, offset) > 0.0f)) {
        info->damage = force;
        info->direction = 0;
    } else {
        info->damage = force + force;
        info->direction = 1;
    }
    if (closest->AsPlayerObject() && closest->AsPlayerObject()->IsInvincible()) {
        info->damage = 0.0f;
    } else if (g_bInMultiplayerMode && g_bTeamDM && g_GameSettings.profile->field_32074 >= 0) {
        IMovingSceneNode *target = closest->AsMovingNode();
        if (target && (target->AsPlayerObject() || target->AsBotObject())) {
            IMovingSceneNode *attacker = source->AsMovingNode();
            if (attacker && attacker->GetTeam() == target->GetTeam())
                info->damage = 0.0f;
        }
    }
    if (closest->AsPlayerObject()) {
        CPlayerObject *player = closest->AsPlayerObject();
        if ((g_bInMultiplayerMode || g_bCoopMultiplayer) && !(player->field_d54 <= 0.0f))
            info->damage = 0.0f;
        CVector3 right;
        closest->GetRightward(right);
        float ahead = Dot(forward, offset);
        float side = Dot(right, offset);
        if (!(side >= -0.7071f))
            player->hud.AddHitDirection(2);
        else if (!(side <= 0.7071f))
            player->hud.AddHitDirection(4);
        else if (!(ahead >= 0.0f))
            player->hud.AddHitDirection(1);
        else
            player->hud.AddHitDirection(3);
    } else {
        if (info->direction == 1)
            info->location = 0;
        else
            info->location = 1;
    }
    if (closest->AsPlayerObject())
        Feedback(closest->AsPlayerObject());
    if (source->AsPlayerObject())
        Feedback(source->AsPlayerObject());
    if (closest->AsPlayerObject() || closest->AsSoldierObject()) {
        ProjImpactSoundEvent event;
        SetType(event, 5);
        CSoldierObject *soldier = source->AsSoldierObject();
        if (soldier) {
            if (soldier->GetCurrentWeaponType() == 23)
                SetType(event, 3);
            else {
                CWeapon *weapon = soldier->GetCurrentWeapon();
                if (weapon) {
                    if (weapon->crc == 0x707c5e7f)
                        SetType(event, 7);
                    else if (weapon->crc == 0x55b7dda2)
                        SetType(event, 8);
                }
            }
        }
        SetDistance(event, 0.0f);
        event.field_24 = GetAzimuth(point, g_scene.GetPlayer(0));
        SetSurface(event, 41);
        event.SendEvent();
    }
    BSObjectTriggerEvent((BSObject *)closest->GetScriptObject(), 40, info, 0, false);
    return 1;
}

bool CImpact::Visit(ISceneNode &node) {
    if (&node == source || !node.GetScriptObject() || node.GetCollisionId() == -1)
        return false;
    CVector3 origin, target, delta;
    if (g_bInMultiplayerMode) {
        IMovingSceneNode *other = node.AsMovingNode();
        IMovingSceneNode *attacker = source->AsMovingNode();
        if (!other || !attacker || other->AsAnimatedPlayerObject() || attacker->AsAnimatedPlayerObject())
            return false;
        CVector3 forward;
        if (source->AsPlayerObject()) {
            CPlayerObject *player = source->AsPlayerObject();
            ((CCamera *)&player->clip)->GetForward(forward);
            ((CCamera *)&player->clip)->GetPosition(origin);
        } else {
            source->GetForward(forward);
            source->GetPosition(origin);
            origin += CVector3(0.0f, 0.0f, 0.75f);
        }
        if (node.AsPlayerObject()) {
            ((CCamera *)&node.AsPlayerObject()->clip)->GetPosition(target);
            target -= CVector3(0.0f, 0.0f, 0.5f);
        } else {
            node.GetPosition(target);
            target += CVector3(0.0f, 0.0f, 0.75f);
        }
        Difference(delta, target, origin);
        CVector3 direction(delta);
        Normalize(direction);
        CVector3 horizontal(direction);
        horizontal.z = forward.z;
        Normalize(horizontal);
        if (Dot(direction, horizontal) <= 0.7f)
            return false;
        direction.z = forward.z;
        Normalize(direction);
        if (!(Dot(direction, forward) >= 0.85f))
            return false;
    } else if (node.GetScriptObject()) {
        if (node.AsSoldierObject() && source->AsSoldierObject()) {
            int targetTeam = 255, sourceTeam = 255;
            BSObject *targetScript = (BSObject *)node.GetScriptObject();
            if (targetScript && targetScript->nativeObject && node.GetAIObject())
                targetTeam = node.GetAIObject()->team;
            BSObject *sourceScript = (BSObject *)source->GetScriptObject();
            if (sourceScript && sourceScript->nativeObject)
                sourceTeam = source->GetAIObject()->team;
            if (targetTeam != 255 && sourceTeam != 255 && (sourceTeam == targetTeam || targetTeam == 0))
                return false;
        }
        CVector3 forward;
        if (source->AsPlayerObject()) {
            if (node.AsSoldierObject() && node.GetAIObject() && !node.GetAIObject()->team)
                return false;
            CPlayerObject *player = source->AsPlayerObject();
            ((CCamera *)&player->clip)->GetForward(forward);
            ((CCamera *)&player->clip)->GetPosition(origin);
        } else {
            if (source->AsSoldierObject() && node.AsStaticObject())
                return false;
            source->GetForward(forward);
            source->GetPosition(origin);
            origin += CVector3(0.0f, 0.0f, 0.75f);
        }
        if (node.AsSoldierObject() || node.AsPlayerObject()) {
            node.GetPosition(target);
            target += CVector3(0.0f, 0.0f, 0.75f);
            Difference(delta, target, origin);
            CVector3 direction(delta);
            Normalize(direction);
            direction.z = forward.z;
            Normalize(direction);
            if (!(Dot(direction, forward) >= 0.85f))
                return false;
        } else {
            CVector3 start(origin), end(forward);
            Normalize(end);
            end *= 1.5f;
            end += start;
            CVolFiber probe(start, end);
            IVolume *volume = (IVolume *)node.GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
            CCollision collision;
            if (volume->TestCollision(probe, collision, false) != 2)
                return false;
            CVector3 step;
            Difference(step, end, start);
            step *= collision.depth;
            CVector3 hit(start);
            hit += step;
            target = hit;
            Difference(delta, target, origin);
        }
    }

    CLine3 line(origin, target);
    CVolFiber ray(line);
    IVolume *world = (IVolume *)((ISceneNode *)g_scene.world)->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
    {
        CCollision collision;
        if (world->TestCollision(ray, collision, true) == 2) {
            CDBTri *surface = (CDBTri *)collision.contacts->feature;
            if (!CSurfaceType::IsShootThru(surface->surface, surface->flags >= 0))
                return false;
        }
    }
    if (!(sqrtf(delta.LengthSquared()) >= distance)) {
        distance = sqrtf(delta.LengthSquared());
        closest = &node;
        point = target;
    }
    return false;
}
