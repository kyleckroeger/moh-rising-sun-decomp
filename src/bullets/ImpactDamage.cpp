// AI-assisted reconstruction from GR8E69. See docs/Bullets.md.
#include "Impact.h"
#include "CameraShake.h"
#include "GameSettings.h"
#include "ScriptTimers.h"
#include "Shell.h"
#include "SoundPlaybackInit.h"
#include "Moh3SoundEvents.h"
#include "Weapon.h"

inline Moh3SoundEvent::Moh3SoundEvent() : field_24(0), field_28(0.0f), field_2c(1),
    field_30(0), volume(1.0f), field_38(1) {}

extern int g_bInMultiplayerMode;
extern int g_bTeamDM;
extern int g_bCoopMultiplayer;
void *BSEventGetEventMemoryBlock(unsigned int);
unsigned short GetAzimuth(const CVector3 &, const CPlayerObject *);
inline ProjImpactSoundEvent::ProjImpactSoundEvent() : field_3c(1) {}

struct BS_STRUCT_HitByBulletInfo_struct {
    BSObject *source;
    float damage;
    int front;
    int bulletType;
    int location;
    int unknown_14[3];
};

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
        info->front = 0;
    } else {
        info->damage = force + force;
        info->front = 1;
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
        if (info->front == 1)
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
