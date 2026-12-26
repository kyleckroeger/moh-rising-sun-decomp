// AI-assisted reconstruction from GR8E69. See docs/Sound.md.
#include "SoundPlaybackInit.h"
#include "Moh3SoundEvents.h"
#include "Bullet.h"
#include "CameraShake.h"
#include "SceneObjects.h"

extern int g_bDisableSound;
extern int g_bInMultiplayerMode;
extern int g_bCoopMultiplayer;
extern float BOT_RUNSPEED;
extern "C" float sqrtf(float);
void MakeNoise(ISceneNode *, int, float, int);
unsigned short GetAzimuth(const CVector3 &, const CPlayerObject *);

inline Moh3SoundEvent::Moh3SoundEvent() : field_24(0), field_28(0.0f), field_2c(1),
    field_30(0), volume(1.0f), field_38(1) {}
inline SceneNodeSoundEmitter::SceneNodeSoundEmitter() {}
inline PositionSoundEmitter::PositionSoundEmitter() { x = 0.0f; y = 0.0f; z = 0.0f; }
inline PositionSoundEmitter::~PositionSoundEmitter() {}
inline OpCodesSoundEvent::OpCodesSoundEvent() {}
inline ReloadSoundEvent::ReloadSoundEvent() : field_3c(0), field_40(0) {}
inline ProjImpactSoundEvent::ProjImpactSoundEvent() : field_3c(1) {}
inline WhizBySoundEvent::WhizBySoundEvent()
    : field_3c(0), field_40(0), field_44(0), field_48(0.0f), field_4c(0), field_50(0.0f) {}

static inline void SetCode(OpCodesSoundEvent &event, int value) { event.field_30 = value; }
static inline void SetField38(OpCodesSoundEvent &event, int value) { event.field_38 = value; }
static inline void SetSurface(OpCodesSoundEvent &event, int value) { event.field_2c = value; }

void PlayEnemyMovement(unsigned short code, int offset, CAnimObject *object) {
    OpCodesSoundEvent event;
    PositionSoundEmitter emitter;
    CVector3 position;
    ((ISceneNode *)object)->GetPosition(position);
    emitter.SetPosition(position);
    event.emitter = &emitter;
    // Noise for AI precedes the audio switch.
    if (g_bInMultiplayerMode && ((ISceneNode *)object)->AsAnimatedPlayerObject() && code == 0xca00) {
        ISceneNode *player = (ISceneNode *)((ISceneNode *)object)->AsAnimatedPlayerObject()->player;
        CVector3 velocity = player->GetWorldLinearVelocity();
        velocity.z = 0.0f;
        float squared = velocity.LengthSquaredXY();
        static float MAKENOISE_MIN_VEL = BOT_RUNSPEED * 0.8f;
        if (!(squared <= MAKENOISE_MIN_VEL * MAKENOISE_MIN_VEL))
            MakeNoise(player, 48, (squared + squared) / (BOT_RUNSPEED * BOT_RUNSPEED), 1);
    }
    if (g_bDisableSound)
        return;
    int opcode = code + offset - 0xca00;
    if (opcode > 99) {
        switch (opcode) {
        case 100:
            opcode = 23;
            break;
        case 101:
            opcode = 27;
            break;
        default:
            return;
        }
    }
    SetCode(event, opcode);
    SetSurface(event, object->groundSound);
    SetField38(event, 0);
    event.SendEvent();
}

void PlayAnimTriggeredSound(int alias, CAnimObject *object) {
    if (g_bDisableSound)
        return;
    ISceneNode *node = (ISceneNode *)object;
    if (node->GetScriptObject()) {
        SceneNodeSoundEmitter emitter;
        emitter.SetSceneNode(node);
        if (node->AsSoldierObject()) {
            ScriptDialogSoundAliasEvent event;
            event.emitter = &emitter;
            event.alias = alias;
            event.SendEvent();
        } else {
            SoundAliasEvent event;
            event.emitter = &emitter;
            event.alias = alias;
            event.SendEvent();
        }
    }
}

static inline void SetCode(ReloadSoundEvent &event, int value) { event.field_30 = value; }

void PlayReloadSound(int weapon, CAnimObject *object) {
    if (g_bDisableSound)
        return;
    ReloadSoundEvent event;
    PositionSoundEmitter emitter;
    if (((ISceneNode *)object)->GetScriptObject()) {
        CVector3 position;
        ((ISceneNode *)object)->GetPosition(position);
        emitter.SetPosition(position);
        event.emitter = &emitter;
    }
    SetCode(event, weapon);
    event.SendEvent();
}

static inline void SetSurface(ProjImpactSoundEvent &event, int value) { event.field_2c = value; }
static inline void SetType(ProjImpactSoundEvent &event, int value) { event.field_3c = value; }
static inline void SetAzimuth(ProjImpactSoundEvent &event, int value) { event.field_24 = value; }
static inline void SetDistance(ProjImpactSoundEvent &event, float value) { event.field_28 = value; }

void PlayImpactSound(unsigned short surface, unsigned short type, const CVector3 &position, bool local) {
    if (g_bDisableSound)
        return;
    ProjImpactSoundEvent event;
    SetType(event, type);
    SetSurface(event, surface);
    if (local) {
        SetAzimuth(event, 0);
        SetDistance(event, 0.0f);
    } else {
        CVector3 origin;
        CPlayerObject *player;
        if (g_bInMultiplayerMode || g_bCoopMultiplayer)
            player = g_scene.FindClosestPlayer(position);
        else
            player = g_scene.GetPlayer(0);
        ((ISceneNode *)player)->GetPosition(origin);
        unsigned short azimuth = GetAzimuth(position, player);
        CVector3 delta = position;
        delta -= origin;
        float distance = sqrtf(delta.LengthSquared());
        SetAzimuth(event, azimuth);
        SetDistance(event, distance + 0.5f);
    }
    event.SendEvent();
}

static inline float DotProduct(const CVector3 &a, const CVector3 &b) {
    float result = a.x * b.x;
    result += a.y * b.y;
    result += a.z * b.z;
    return result;
}

void PlayBackgroundImpactSound(CBullet *bullet, int surface) {
    if (g_bDisableSound)
        return;
    CVector3 velocity;
    bullet->GetVelocity(velocity);
    if (DotProduct(velocity, velocity) < 0.01f)
        return;
    CProjectileBullet *projectile = bullet->AsProjectile();
    CThrownBullet *thrown = bullet->AsThrown();
    if (thrown && ++thrown->impactCount > 3)
        return;
    CVector3 position;
    CVector3 origin;
    bullet->GetPosition(position);
    CPlayerObject *player;
    if (g_bInMultiplayerMode || g_bCoopMultiplayer)
        player = g_scene.FindClosestPlayer(position);
    else
        player = g_scene.GetPlayer(0);
    ((ISceneNode *)player)->GetPosition(origin);
    unsigned short azimuth = GetAzimuth(position, player);
    position -= origin;
    float distance = sqrtf(position.LengthSquared());
    ProjImpactSoundEvent event;
    event.field_2c = surface;
    if (projectile) {
        SetType(event, 1);
    } else {
        SetType(event, 2);
        if (thrown) {
            if (thrown->type == 4)
                SetType(event, 6);
            else
                SetType(event, 2);
        }
    }
    event.field_24 = azimuth;
    event.field_28 = distance;
    event.SendEvent();
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline void Difference(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

int PlayBulletWhiz(const CVector3 &position, const CVector3 &velocity, CPlayerObject *player) {
    if (g_bDisableSound)
        return -12;
    unsigned short start = GetAzimuth(position, player);
    CVector3 delta;
    CVector3 origin;
    ((ISceneNode *)player)->GetPosition(origin);
    Difference(delta, origin, position);
    float distance = sqrtf(delta.LengthSquared());
    Normalize(delta);
    CVector3 direction = velocity;
    Normalize(direction);
    float dot = DotProduct(delta, direction);
    // Advance by twice the absolute projection onto the flight direction.
    float offset = __builtin_fabsf(distance * dot) * 2.0f;
    CVector3 step(direction.x * offset, direction.y * offset, direction.z * offset);
    CVector3 end;
    end.x = position.x + step.x;
    end.y = position.y + step.y;
    end.z = position.z + step.z;
    unsigned short finish = GetAzimuth(end, player);
    WhizBySoundEvent event;
    event.field_3c = start;
    event.field_40 = finish;
    event.field_28 = distance;
    return event.SendEvent();
}
