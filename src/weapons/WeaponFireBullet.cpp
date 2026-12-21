// AI-assisted GR8E69 reconstruction. Compared with the CC0-1.0 Frontline
// weapon_bullet.cpp by kyleckroeger and contributors. See docs/Weapons.md.
#include "ScriptProjectile.h"
#include "Bullet.h"
#include "ParticleClock.h"
#include "GameSettings.h"
#include "SoundEventInit.h"
#include "StringCRC.h"
#include "CameraShake.h"
#include "AIBot.h"

extern "C" float sqrtf(float);
extern int g_bInMultiplayerMode;
extern int g_bCoopMultiplayer;
extern bool g_bEnableRealisticBulletMomentum;
float MathFunRandomReal(float, float);
unsigned short GetAzimuth(const CVector3 &, const CPlayerObject *);
void MakeNoise(ISceneNode *, int, float, int);

inline PositionSoundEmitter::PositionSoundEmitter() { x = 0.0f; y = 0.0f; z = 0.0f; }
inline SoundAliasEvent::~SoundAliasEvent() {}
inline PositionSoundEmitter::~PositionSoundEmitter() {}
inline GunshotSoundEvent::GunshotSoundEvent()
    : field_3c(1), field_40(0), field_44(0), field_48(0), field_4c(0) {}

static inline void SetCross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    out.x = r.x;
    out.y = r.y;
    out.z = r.z;
}

static inline void TransformVector(CVector3 &aim, const CMatrix &m, const CVector3 &v) {
    CVector3 out;
    out.x = v.x * m.row[0].x + v.y * m.row[1].x + v.z * m.row[2].x;
    out.y = v.x * m.row[0].y + v.y * m.row[1].y + v.z * m.row[2].y;
    out.z = v.x * m.row[0].z + v.y * m.row[1].z + v.z * m.row[2].z;
    aim = out;
}

static inline bool IsProjectile(const WeaponProperties *p) { return p->projectile != 0; }
static inline bool IsGrenade(const WeaponProperties *p) {
    int type = p->bulletIndex;
    return type == 1 || type == 2;
}

void CWeapon::FireBullet() {
    CBullet *last = 0;
    CMatrix rotation;
    if (!CMatrix::s_ClassInit) CMatrix::InitClass();
    for (int i = 0; i < properties->bulletsPerShot; ++i) {
        CVector3 start;
        start = position;
        CVector3 aim(direction);
        CVector3 axis, right;
        if (!((float)__builtin_fabs(aim.z) >= (float)__builtin_fabs(aim.x))) {
            axis.Set(0.0f, 0.0f, 1.0f);
            SetCross(right, aim, axis);
        } else {
            axis.Set(1.0f, 0.0f, 0.0f);
            SetCross(right, axis, aim);
        }
        float angle = MathFunRandomReal(properties->turretSpread, -properties->turretSpread);
        rotation.BuildRot(right, angle);
        rotation.Rotate(direction, MathFunRandomReal(0.0f, 3.1415927f));

        CPlayerObject *player = holder->AsPlayerObject();
        if (player) {
            holder->TriggerScriptEvent(24, 0, false);
            if (!properties->projectile && IsGrenade(properties)) {
                CVector3 vertical(0.0f, 0.0f, 1.0f);
                CVector3 lateral, up, pitch;
                SetCross(lateral, aim, vertical);
                SetCross(up, lateral, aim);
                SetCross(pitch, aim, up);
                rotation.BuildRot(pitch, 0.2617991865f);
            }
        }
        TransformVector(aim, rotation, direction);
        if (holder != (ISceneNode *)player && !properties->projectile &&
            IsGrenade(properties)) {
            aim.z = 0.0f;
            float horizontal = sqrtf(aim.LengthSquaredXY());
            aim.z = horizontal * 0.577f;
            if (g_bInMultiplayerMode) {
                CBotObject *bot = holder->AsBotObject();
                if (bot && bot->highAngleGrenade) aim.z = horizontal * 1.428f;
            }
        }
        float length = sqrtf(aim.LengthSquared());
        if (length != 0.0f) aim *= 1.0f / length;
        float speed = properties->bulletSpeedScale * field_36c;
        if (g_bEnableRealisticBulletMomentum && holder) {
            IMovingSceneNode *moving = holder->AsMovingNode();
            if (moving) {
                CVector3 velocity = moving->GetWorldLinearVelocity();
                aim.x = aim.x * speed + velocity.x;
                aim.y = aim.y * speed + velocity.y;
                aim.z = aim.z * speed + velocity.z;
                speed = sqrtf(aim.LengthSquared());
                aim *= 1.0f / speed;
            }
        }
        if (crc == 0x2fbf9e01 || crc == (int)0xc0460bce) {
            if (field_368) {
                rotation.SetPos(start);
                rotation.SetFront(aim);
                IParticleSystem *effect = CPSManager::Create(field_368, true, (eParticleSystem)0);
                if (effect) effect->SetTMLocalToWorld(rotation);
            }
            field_310 += properties->refireRate;
            return;
        }
        if (crc == (int)0xa556e521 || crc == 0x7b1b47c7) muzzlePuff = 1;
        last = g_pBulletFactory->CreateBullet(properties->bulletIndex, properties->projectile != 0,
                                              start, aim, speed, (EClsnId)(field_24 ? 30 : bulletClass),
                                              shootValue, holder);
        if (!last) {
            field_310 += properties->refireRate;
            return;
        }
        if ((g_bInMultiplayerMode || g_bCoopMultiplayer) && player && player->body)
            g_scene.ExcludeCollision(*(ISceneNode *)player->body, *last, -1);
        if (!IsProjectile(properties)) {
            CThrownBullet *thrown = last->AsThrown();
            if (!(shootValue2 < 0.0f)) thrown->SetDetonationTime(shootValue2);
        } else {
            muzzleFlashStatus = 1;
            muzzlePuff = 1;
        }
    }
    if (!g_cheats.infiniteAmmo) --loadedAmmo;
    field_30 = 1;

    if (holder && holder->AsHierObject() &&
        ((CStaticObjectInterface *)holder->AsHierObject())->AsHierTankObject() && (crc == 0x2b31aa85 || crc == (int)0xa2401755)) {
        if (weaponClass == 21) {
            PositionSoundEmitter emitter;
            CVector3 point;
            holder->GetPosition(point);
            emitter.SetPosition(point);
            SoundAliasEvent event;
            event.alias = GetStringCRC("WpnFire_TankTurret");
            event.emitter = &emitter;
            event.SendEvent();
        }
    } else {
        GunshotSoundEvent shot;
        GunshotSoundEvent &event = shot;
        int sound = properties->soundType;
        event.field_24 = 0;
        event.field_40 = 0;
        event.field_28 = 0.0f;
        event.field_44 = 0;
        event.field_38 = 0;
        if (holder->AsPlayerObject()) {
            event.field_38 = 1;
            event.field_28 = 0.0f;
            event.field_24 = 0;
            event.field_40 = 0;
            event.field_44 = 0;
        } else if (IsProjectile(properties) || (crc == 0x2b31aa85 || crc == (int)0xa2401755)) {
            CVector3 point;
            holder->GetPosition(point);
            CPlayerObject *listener = g_scene.GetPlayer(0);
            shot.field_24 = GetAzimuth(point, listener);
            CVector3 listenerPosition;
            ((ISceneNode *)listener)->GetPosition(listenerPosition);
            point -= listenerPosition;
            shot.field_28 = sqrtf(point.LengthSquared());
            last->GetPosition(point);
            shot.field_40 = GetAzimuth(point, listener);
            point -= listenerPosition;
            shot.field_44 = (int)sqrtf(point.LengthSquared());
            if (field_368) {
                rotation.SetPos(position);
                IParticleSystem *effect = CPSManager::Create(field_368, true, (eParticleSystem)0);
                if (effect) effect->SetTMLocalToWorld(rotation);
            }
        }
        shot.field_3c = sound;
        shot.field_4c = properties->clipSize;
        shot.field_48 = loadedAmmo;
        shot.SendEvent();
    }
    MakeNoise(holder, 1, properties->noise, 10);
    field_310 += properties->refireRate;
}
