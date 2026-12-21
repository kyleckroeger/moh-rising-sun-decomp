// AI-assisted GR8E69 reconstruction. Compared with the CC0-1.0 Frontline
// thrownbullet_tail.cpp by kyleckroeger and contributors. See docs/Bullets.md.
#include "Bullet.h"
#include "Fiber.h"
#include "Light.h"
#include "StringCRC.h"
#include "GameSettings.h"
#include "ObjCreate.h"
#include "ObjCreateDummy.h"
#include "ScriptTimers.h"
#include "ParticleClock.h"
#include "AIBehavior.h"

extern "C" int rand();
extern "C" float sqrtf(float);
extern bool g_bIsRubberGrenadeCheatEnabled;
void DebugMsg(const char *, ...);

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

static inline CVector3 RandomSpin() {
    float x = rand() * 4.656612873077393e-10f;
    float y = rand() * 4.656612873077393e-10f;
    float z = rand() * 4.656612873077393e-10f;
    return CVector3(x, y, z);
}

static inline void SetScaled(CVector3 &r, const CVector3 &v, float scale) {
    r.x = v.x * scale;
    r.y = v.y * scale;
    r.z = v.z * scale;
}

static inline void AttachLight(CThrownBullet *bullet) {
    CLight *attached = CLight::Create(0xa2401755u);
    if (attached) {
        attached->SetTMLocalToWorld(bullet->localToWorld);
        bullet->light.Assign(attached);
    }
}

static inline void CreateTrail(CThrownBullet *bullet) {
    IParticleSystem *system = CPSManager::Create(GetStringCRC("bazooka_trail"), true, (eParticleSystem)0);
    if (system) {
        bullet->trail = system->AsProceduralParticleSystem();
        if (!bullet->trail) system->Destroy();
    }
}

static inline void SetTrailVelocity(CThrownBullet *bullet) {
    CVector3 perSecond;
    SetScaled(perSecond, bullet->velocity, 60.0f);
    ((CParticleSystem *)bullet->trail)->SetSystemInitialVelocity(perSecond);
}

void CThrownBullet::Init(EThrownBulletTypes kind, ThrownBulletProperties_struct *props,
                         const CVector3 &start, const CVector3 &direction, float speed, EClsnId id,
                         float power, ISceneNode *firedBy, bool keep) {
    CBullet::Init(keep);
    if (keep && owner) g_scene.IncludeCollision(*owner.operator->(), *this);
    type = kind;
    properties = props;
    field_b0 = props->fuseFrames;
    position = start;
    collisionId = id;
    bit31 = 0;
    bit30 = 0;
    explodeNow = 0;
    bit26 = 0;
    beingHandled = 0;
    noCatch = 0;
    caught = !props->timed;
    light.Assign(0);
    trail = 0;
    impactCount = 0;
    owner.Assign(firedBy);

    static float maxPower = 1.0f;
    static float minPower = 0.1f;
    power *= 0.001953125f;
    if (owner && owner->AsSoldierObject()) {
        switch (kind) {
        case 0: power = maxPower * 0.25f; break;
        case 8: power = maxPower * 0.5f; break;
        default: power *= maxPower; break;
        }
    } else {
        power = (maxPower - minPower) * power + minPower;
    }
    velocity = direction;
    Normalize(velocity);
    velocity *= speed * properties->weight * power;
    spin = velocity;
    localToWorld.BuildTrans(start);
    CVector3 front(direction);
    CVector3 right, up;
    const CVector3 &n = front;
    float length = sqrtf(front.LengthSquared());
    if (length != 0.0f) front *= 1.0f / length;
    if (!(__builtin_fabs(n.z) >= __builtin_fabs(n.x))) {
        up.Set(0.0f, 0.0f, 1.0f);
        SetCross(right, front, up);
        SetCross(up, right, front);
    } else {
        if (!(front.y >= 0.0f)) right.Set(-1.0f, 0.0f, 0.0f);
        else right.Set(1.0f, 0.0f, 0.0f);
        SetCross(up, right, front);
        SetCross(right, front, up);
    }
    localToWorld.SetFront(front);
    localToWorld.SetRight(right);
    localToWorld.SetUp(up);
    g_scene.Add(*this, 0);
    CVector3 top, bottom;
    top.Set(0.0f, -sqrtf(velocity.LengthSquared()), 0.0f);
    bottom.Set(0.0f, 0.0f, 0.0f);
    ((CVolFiber *)localVolume)->Set(top, bottom);

    switch (type) {
    case 4:
        bit29 = 0;
        field_170.Set(0.0f, 0.0f, 0.0f);
        SetScaled(field_190, RandomSpin(), -1.3962636f);
        break;
    case 2:
        field_170.Set(0.0f, 0.0f, 0.0f);
        field_190 = CVector3(0.0f, 1.3962636f, 1.3962636f);
        break;
    case 1:
    case 5:
    case 7:
        field_170.Set(0.0f, 0.0f, 0.0f);
        SetScaled(field_190, RandomSpin(), -0.4188791f);
        break;
    case 0:
    case 8:
        bit29 = 0;
        field_170.Set(0.0f, 0.0f, 0.0f);
        field_190.Set(0.0f, 0.0f, 0.0f);
        AttachLight(this);
        CreateTrail(this);
        if (trail) {
            SetTrailVelocity(this);
            trail->SetTMLocalToWorld(localToWorld);
        }
        break;
    case 9:
        bit29 = 1;
        field_170.Set(0.0f, 0.0f, 0.0f);
        field_190.Set(0.0f, 0.0f, 0.0f);
        CreateTrail(this);
        if (trail) {
            SetTrailVelocity(this);
            trail->SetTMLocalToWorld(localToWorld);
            ((CParticleSystem *)trail)->SetParticleLifetime(0.6f);
        }
        break;
    case 6:
    case 10:
    case 11:
        if (type == 11) bit29 = 1;
        else bit29 = 0;
        field_170.Set(0.0f, 0.0f, 0.0f);
        field_190.Set(0.0f, 0.0f, 0.0f);
        AttachLight(this);
        CreateTrail(this);
        if (trail) {
            SetTrailVelocity(this);
            ((CParticleSystem *)trail)->SetLocalToWorld(localToWorld);
        }
        break;
    default:
        DebugMsg("WARNING: Unknown thrown bullet type in Init.  Type %d\n", type);
    }
    field_180 = field_170;
    ((BSGO_Dummy *)scriptNode)->proximityData[1] = 0;
    ((BSGO_Dummy *)scriptNode)->proximityData[0] = 0;
    ((BSGO_Dummy *)scriptNode)->proximityData[3] = 0;
    ((BSGO_Dummy *)scriptNode)->proximityData[2] = 0;
    ((BSGO_Dummy *)scriptNode)->script = 0;
    ((BSGO_Dummy *)scriptNode)->sceneNode.Assign(this);

    CSoldierObject *soldier = owner ? owner->AsSoldierObject() : 0;
    if (soldier) {
        for (BSGO_Basic *obj = (BSGO_Basic *)g_pGermanList; obj; obj = obj->next) {
            if (obj->GetSceneNode()->AsSoldierObject() == soldier) {
                BSObjectTriggerEvent(obj->script, 250, this, 0, true);
                break;
            }
        }
    }
    if (g_bIsRubberGrenadeCheatEnabled || g_cheats.keepGrenadeSpeed) {
        properties->friction = 0.0f;
        properties->bounce = 1.0f;
    }
    if (type == 1 || type == 2) CGrenadeResponseBehavior::GrenadeAlive(this);
    if (type == 10 || type == 11) {
        explosionParticleSystems[0] = GetStringCRC("Pls_dustBall06");
        explosionParticleSystems[1] = GetStringCRC("Pls_dirtBlast01");
        explosionParticleSystems[2] = GetStringCRC("Pls_fieryBlast17");
    } else if (type != 5) {
        explosionParticleSystems[0] = GetStringCRC("Pls_smoke01");
        explosionParticleSystems[1] = GetStringCRC("Pls_spark01");
        explosionParticleSystems[2] = GetStringCRC("Pls_lightFlash01");
        explosionParticleSystems[3] = GetStringCRC("grenade_blast");
    } else {
        explosionParticleSystems[0] = GetStringCRC("smoke_grenade");
    }
}
