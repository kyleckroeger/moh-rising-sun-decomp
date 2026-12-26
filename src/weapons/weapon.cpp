// AI-assisted reconstruction from GR8E69 weapon.cpp. FireBullet was compared with the CC0-1.0 Frontline
// weapon_bullet.cpp by kyleckroeger and contributors. See docs/Weapons.md.
#include "DwiContainers.h"
#include "Sphere.h"
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "CRC.h"
#include "Weapon.h"
#include "ScriptStartup.h"
#include "ScriptTimers.h"
#include "Toilet.h"
#include "../game-containers/EALAResource.h"
#include "AIBehavior.h"
#include "BulletFactory.h"
#include "CDBObject.h"
#include "CLine3.h"
#include "Fiber.h"
#include "GameSettings.h"
#include "Volume.h"
#include "WorldObject.h"
#include "ScriptProjectile.h"
#include "Bullet.h"
#include "ParticleClock.h"
#include "SoundEventInit.h"
#include "StringCRC.h"
#include "CameraShake.h"
#include "AIBot.h"
#include "ParticleRecipe.h"

CWeapon::CWeapon() {
    reserveAmmo = 0;
    loadedAmmo = 0;
    crc = 0;
    field_310 = 0.0f;
    shootType = (EWeaponShootType)1;
    properties = 0;
    shootValue2 = -1.0f;
    field_24 = 0;
}

CWeapon::~CWeapon() {}

extern "C" float sqrtf(float);
float MathFunRandomReal(float, float);
void DebugMsg(const char *, ...);
extern "C" int strcasecmp(const char *, const char *);

class CStaticObjectFactory {
  public:
    static CStaticMesh *GetStaticMesh(int, int);
};

namespace EALA {
namespace Character {
class State : public Resource {
  public:
    static Resource::Pointer<State> Load(const char *);
};
}
}

// Descriptive helper.
static inline void Clear(CVector3 &v) { v.x = v.y = v.z = 0.0f; }

void CWeapon::Init(int id, WeaponProperties_struct *data, ISceneNode *owner, short ammo) {
    CStaticObject::Init();
    if (!data)
        DebugMsg("no properties for weapon with crc: 0x%x \n", id);
    field_30 = 0;
    shootType = (EWeaponShootType)1;
    crc = id;
    field_310 = 0.0f;
    infiniteAmmo = 0;
    field_358 = 4.0f;
    holder = owner;
    properties = data;
    weaponClass = data->weaponType;
    model = data->model;
    field_354 = 0.0f;
    forceProximityUpdate = 0;
    field_27 = 0;
    muzzleFlashStatus = 0;
    field_36c = 1.0f;
    field_24 = 0;
    reserveAmmo = ammo > data->infoValue1 ? data->infoValue1 : ammo;
    DoneReloading();
    Clear(position);
    if (holder) {
        int collision = holder->GetCollisionId();
        switch (collision) {
        case 2:
        case 13:
        case 23:
            if (properties->projectile)
                bulletClass = 4;
            else
                bulletClass = 10;
            break;
        case 1:
            if (properties->projectile)
                bulletClass = 3;
            else
                bulletClass = 9;
            break;
        case 5:
            if (properties->projectile)
                bulletClass = 6;
            else
                bulletClass = 11;
            break;
        case 31:
        case 33:
        case 35:
        case 37:
        case 39:
        case 41:
        case 43:
            bulletClass = collision + 1;
            break;
        default:
            bulletClass = -1;
            break;
        }
    }
    ConfigMuzzleFlash();
    const char *name = 0;
    LevelFileContentsStruct_ *resource = TLT_FindNextResourceByTypeAndVal((TLTResourceID)20, 1, id, 0);
    if (resource)
        name = (const char *)resource->data[2]->value;
    if (name) {
        CreateBSObject(name, &script, 0, 0, 0);
        BSObjectTriggerEvent(script, 41, 0, (BSObject *)owner->GetScriptObject(), true);
        model = CStaticObjectFactory::GetStaticMesh(id, -1);
        if (!strcasecmp(name, "NullWeapon"))
            SetDrawEnabled(false);
    } else {
        script = 0;
    }
    if (resource) {
        const char *file = (const char *)resource->data[4]->value;
        if (file)
            state = EALA::Character::State::Load(file);
        field_364 = *(float *)resource->data[5]->values;
        field_368 = resource->data[6]->value;
    }
    trigger.proximityData[0] = trigger.proximityData[1] = 0;
    trigger.proximityData[2] = trigger.proximityData[3] = 0;
    trigger.script = 0;
    trigger.sceneNode = (ISceneNode *)this;
}

class CDrawContext;
struct BSGO_Basic;
void ForceUpdateProximityTriggerStatus(BSGO_Basic *, bool);
void CWeapon::RegisterWithAI() {
    if (script) {
        // Record 3 of the resource found for this weapon holds the behaviour CRC.
        int behaviorCRC = TLT_FindNextResourceByTypeAndVal((TLTResourceID)20, 1, crc, 0)->data[3]->value;
        CAIObject *ai = ((ISceneNode *)holder->AsSoldierObject())->GetAIObject();
        ((CPistolBehavior *)ai->FindMatchingBehaviorByCRC(behaviorCRC))->SetWeaponScript(script);
    }
}
int CWeapon::SupportsCoverpointBehavior() {
    switch (weaponClass) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        return 1;
    default:
        return 0;
    }
}
int CWeapon::SupportsGrenadeResponseBehavior() {
    switch (weaponClass) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        return 1;
    default:
        return 0;
    }
}
void CWeapon::Shutdown() {
    if (script) {
        DestroyBSObject(script);
        script = 0;
    }
}
void *CWeapon::GetBulletSprite() const {
    return g_pBulletFactory->GetBulletSprite(properties->projectile != 0, properties->bulletIndex);
}
void CWeapon::Shoot(EWeaponShootType type, float value, float value2) {
    shootType = type;
    shootValue = value;
    if (value2 != -1.0f) shootValue2 = value2;
}
void CWeapon::AddAmo(short count) {
    if (reserveAmmo + loadedAmmo == 0) reloading = 1;
    reserveAmmo += count;
    if (reserveAmmo > properties->infoValue1) reserveAmmo = properties->infoValue1;
    if (weaponClass == 7 && reserveAmmo == properties->infoValue1) reserveAmmo--;
}
void CWeapon::SetAmmo(unsigned int loaded, unsigned int reserve) {
    loadedAmmo = loaded;
    reserveAmmo = reserve;
}
void CWeapon::Empty() {
    loadedAmmo = reserveAmmo = 0;
}
void CWeapon::StartReloading() { reloading = 1; }
void CWeapon::ReloadSingle() {
    if (loadedAmmo < properties->clipSize && reserveAmmo > 0) {
        loadedAmmo++;
        reserveAmmo--;
    }
}
void CWeapon::DoneReloading() {
    reloading = 0;
    int infinite = infiniteAmmo;
    if (infinite) {
        loadedAmmo = properties->clipSize;
    } else if (loadedAmmo + reserveAmmo < properties->clipSize) {
        loadedAmmo += reserveAmmo;
        reserveAmmo = 0;
    } else {
        reserveAmmo -= properties->clipSize - loadedAmmo;
        loadedAmmo = properties->clipSize;
    }
}
void CWeapon::BeginUpdate(float elapsed) {
    if (forceProximityUpdate) ForceUpdateProximityTriggerStatus((BSGO_Basic *)&trigger, true);
    CStaticObject::BeginUpdate(elapsed);
}
void CWeapon::Draw(CDrawContext &context) {
    if (model && !holder->AsPlayerObject()) CStaticObject::Draw(context);
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f) v *= 1.0f / length;
}
static inline void SetCross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 r;
    r.x = a.y * b.z - a.z * b.y;
    r.y = a.z * b.x - a.x * b.z;
    r.z = a.x * b.y - a.y * b.x;
    out.x = r.x;
    out.y = r.y;
    out.z = r.z;
}
void CWeapon::Update(float dt, bool paused) {
    field_30 = 0;
    if (g_cheats.infiniteAmmo && reserveAmmo == 0) reserveAmmo = 1;
    switch (shootType) {
    case 0:
        if (!(field_310 > 0.0f)) {
            if (loadedAmmo > 0) {
                if (!reloading && !paused) FireBullet();
            } else if (!reloading && !paused) {
                if (holder) holder->TriggerScriptEvent(26, (void *)reserveAmmo, false);
                reloading = 1;
            }
        } else {
            field_310 -= dt;
        }
        if (field_310 > 0.0f) break;
        if (holder && !paused) holder->TriggerScriptEvent(21, 0, true);
        break;
    case 1:
        if (!(field_310 <= 0.0f)) {
            field_310 -= dt;
            if (!(field_310 > 0.0f) && holder && !paused) holder->TriggerScriptEvent(21, 0, true);
        }
        if (loadedAmmo <= 0 && !reloading && !paused) {
            if (holder) holder->TriggerScriptEvent(26, (void *)reserveAmmo, false);
            reloading = 1;
        }
        break;
    case 3:
        shootType = (EWeaponShootType)1;
        if (!paused) FireBullet();
        if (loadedAmmo <= 0 && !paused) {
            if (holder) holder->TriggerScriptEvent(26, (void *)reserveAmmo, false);
            AddAmo(properties->clipSize);
            DoneReloading();
        }
        break;
    case 2:
        shootType = (EWeaponShootType)1;
        if (!paused) {
            FireBullet();
            if (loadedAmmo <= 0) {
                StartReloading();
                DoneReloading();
            }
        }
        break;
    }
    if (forceProximityUpdate) {
        const float drop = 0.05f;
        CCollision collision;
        IVolume *world = (IVolume *)((ISceneNode *)g_scene.world)->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CVector3 bottom = transform.GetPos();
        bottom.z -= drop;
        CLine3 line(CVector3(bottom.x, bottom.y, bottom.z + 1.0f), bottom);
        CVolFiber fiber(line);
        CCDBObject::DisablePassThru(true);
        int result = world->TestCollision(fiber, collision, true);
        CCDBObject::DisablePassThru(false);
        if (result == 1) {
            transform.Translate(velocity);
            velocity.z = dt * -0.002727675484f + velocity.z;
        } else {
            velocity.z = 0.99f - collision.depth;
            transform.Translate(velocity);
            velocity.z = 0.0f;
            CVector3 right(collision.contacts->normal);
            CVector3 front = transform.GetFront();
            CVector3 up;
            SetCross(up, right, front);
            SetCross(front, up, right);
            Normalize(up);
            Normalize(front);
            transform.SetFront(front);
            transform.SetRight(right);
            transform.SetUp(up);
            forceProximityUpdate = 0;
        }
    }
    if (muzzleFlashStatus) {
        field_35c = MathFunRandomReal(0.0f, 12.56637061f);
        field_27 = 1;
        if (!field_30) {
            field_354 += dt;
            if (!(field_354 <= field_358)) {
                muzzleFlashStatus = 0;
                field_27 = 0;
                field_354 = 0.0f;
            }
        }
    }
}

extern int g_bInMultiplayerMode;
extern int g_bCoopMultiplayer;
extern bool g_bEnableRealisticBulletMomentum;
unsigned short GetAzimuth(const CVector3 &, const CPlayerObject *);
void MakeNoise(ISceneNode *, int, float, int);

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
        holder->AsHierObject()->AsHierTankObject() && (crc == 0x2b31aa85 || crc == (int)0xa2401755)) {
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

extern void *g_pStaticObjectMuzzleFlashNPC;
float CWeapon::GetBulletSpeed() const {
    return g_pBulletFactory->GetBulletWeight(properties->projectile != 0, properties->bulletIndex) * properties->bulletSpeedScale;
}
int CWeapon::GetWeaponSoundType() const { return properties->soundType; }
void CWeapon::SetInfiniteAmo(bool infinite) { infiniteAmmo = infinite; }
void CWeapon::ConfigMuzzleFlash() { muzzleFlash = g_pStaticObjectMuzzleFlashNPC; }
unsigned int CWeapon::GetMuzzleFlashStatus() { return muzzleFlashStatus; }
void CWeapon::CreateMuzzlePuff(int id, const CMatrix &m) {
    if (muzzlePuff) {
        IParticleSystem *puff = CPSManager::Create(id, true, eParticleSystemDefault);
        if (puff) puff->SetTMLocalToWorld(m);
    }
}
