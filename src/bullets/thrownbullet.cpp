// AI-assisted reconstruction from GR8E69 thrownbullet.cpp: grenades, rockets and other bullets that a trail, a light or
// gravity follows. Init was compared with the CC0-1.0 Frontline thrownbullet.cpp by kyleckroeger and contributors.
// See docs/Bullets.md.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "GameObjects.h"
#include "CRC.h"
#include "Bullet.h"
#include "AIBehavior.h"
#include "BasisRotation.h"
#include "BulletFactory.h"
#include "DrawContext.h"
#include "Explosion.h"
#include "Fiber.h"
#include "GameSettings.h"
#include "IDestructible.h"
#include "Light.h"
#include "MatrixProduct.h"
#include "ObjCreate.h"
#include "ObjCreateDummy.h"
#include "ParticleClock.h"
#include "PlayerObject.h"
#include "SceneObjects.h"
#include "ScriptTimers.h"
#include "SoundEventInit.h"
#include "StaticMesh.h"
#include "StringCRC.h"
#include "Viewport.h"

class BSGO_Basic;
class TriggerObject;
extern "C" int rand();
extern "C" float sqrtf(float);
void DebugMsg(const char *, ...);
void ForceUpdateProximityTriggerStatus(BSGO_Basic *, bool);
int BSSendMessage(unsigned short, BSObject *, TriggerObject *, BSObject *, void *);
extern bool g_bIsRubberGrenadeCheatEnabled;
extern int g_bInMultiplayerMode;
extern CStaticObject *g_pStaticObjectGrenade, *g_pStaticObjectBazooka, *g_pStaticObjectStickGrenade;
extern CStaticObject *g_pStaticObjectKnife, *g_pStaticObjectWrench;

CThrownBullet::CThrownBullet() { bulletKind = 2; }

CThrownBullet::~CThrownBullet() {}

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
    localVolume.Set(top, bottom);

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
    scriptNode.proximityData[1] = 0;
    scriptNode.proximityData[0] = 0;
    scriptNode.proximityData[3] = 0;
    scriptNode.proximityData[2] = 0;
    scriptNode.script = 0;
    scriptNode.sceneNode.Assign(this);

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

void CThrownBullet::Shutdown() {
    CBullet::Shutdown();
    lightVolumes.Reset();
}

void CThrownBullet::MarkForDestruction(int delay) {
    if (type == 1 || type == 2) CGrenadeResponseBehavior::GrenadeDestroyed(this);
    ISubject::MarkForDestruction(delay);
    if (light) {
        ((ISubject *)light.operator->())->MarkForDestruction(delay);
        light.Assign(0);
    }
    if (trail) {
        trail->DeActivate();
        trail = 0;
    }
    noCatch = 1;
    g_scene.Remove(*this);
    collisionId = (EClsnId)-1;
}

void CThrownBullet::Destroy() { g_pBulletFactory->DestroyBullet(this); }

static inline void SetSum(CVector3 &r, const CVector3 &a, const CVector3 &b) { r.x = a.x + b.x; r.y = a.y + b.y; r.z = a.z + b.z; }

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float sum = a.x * b.x + a.y * b.y;
    sum += a.z * b.z;
    return sum;
}

static inline void Negate(CVector3 &v) {
    v.x = -v.x;
    v.y = -v.y;
    v.z = -v.z;
}

void CThrownBullet::OnCollision(const CCollision &collision) {
    ISceneNode *other = (ISceneNode *)(collision.first != (void *)this ? collision.first : collision.second);
    if (other->GetCollisionId() == 8) {
        g_scene.ExcludeCollision(*this, *other, -1);
        return;
    }
    if (noCatch) return;
    if (explodeNow) return;
    if (!(collision.depth >= field_b4)) {
        CVector3 normal(collision.contacts->normal);
        if (!(Dot(normal, velocity) <= 0.0f)) Negate(normal);
        field_160 = normal;
        bit30 = 1;
        field_b4 = collision.depth;
    }
    switch (type) {
    case 4:
        bit29 = 1;
        break;
    case 0:
    case 6:
    case 8:
    case 9:
    case 10:
    case 11:
        if (!bit30) return;
        Explode();
        break;
    default:
        DebugMsg("WARNING: Unknown thrown bullet type in OnCollision.  Type %d\n", type);
        break;
    case 1:
    case 2:
    case 5:
    case 7:
        break;
    }
    if (bit30) {
        ISceneNode *hit = (ISceneNode *)(collision.first != (void *)this ? collision.first : collision.second);
        hit->HandleBulletCollision(this, collision);
    }
}

void CThrownBullet::Penetrate(const CCollision &) {
    const float eps = 0.02f;
    CVector3 normal(field_160);
    CVector3 offset;
    GetForward(offset);
    float dot = Dot(offset, normal);
    if (!(dot <= 0.0f))
        SetScaled(offset, normal, eps);
    else
        SetScaled(offset, normal, -0.02f);
    CVector3 next;
    SetSum(next, localToWorld.GetPos(), offset);
    localToWorld.SetPos(next);
    position = next;
    bit30 = 0;
    explodeNow = 0;
}

static inline void SetDiff(CVector3 &r, const CVector3 &a, const CVector3 &b) { r.x = a.x - b.x; r.y = a.y - b.y; r.z = a.z - b.z; }

// As Dot, summed in one expression; the compiler orders the products differently.
static inline float DotInOrder(const CVector3 &a, const CVector3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

static inline float SumOfSquares(const CVector3 &v) {
    float sum = v.x * v.x + v.y * v.y;
    sum += v.z * v.z;
    return sum;
}

int CThrownBullet::Constrain(float) {
    if (!bit30) return 1;
    float speed = 1.0f;
    if (g_cheats.keepGrenadeSpeed) speed = sqrtf(velocity.LengthSquared());
    CVector3 normal(field_160);
    const CVector3 &n = normal;
    if (!(n.z <= 0.7f)) bit31 = 1;
    float dot = DotInOrder(velocity, normal);
    if (!(dot <= 0.0f)) {
        Negate(field_160);
        normal = field_160;
        dot = DotInOrder(velocity, normal);
    }
    normal *= dot + dot;
    velocity -= normal;
    CVector3 along, across;
    float d = DotInOrder(field_160, velocity);
    SetScaled(along, field_160, d);
    SetDiff(across, velocity, along);
    along *= properties->bounce;
    if (!(SumOfSquares(along) >= 0.0001f) && bit31) along.Zero();
    CVector3 up(0.0f, 0.0f, 1.0f);
    float steep = DotInOrder(up, field_160);
    if (!(steep <= 0.0f)) {
        float cube = steep * steep;
        cube *= steep;
        steep = cube;
    }
    else steep = 0.0f;
    across *= 1.0f - steep * properties->friction;
    along += across;
    velocity = along;
    if (g_cheats.keepGrenadeSpeed) {
        float now = sqrtf(velocity.LengthSquared());
        if (!(now <= 0.01f) && !(speed <= 0.01f)) velocity *= speed / now;
    }
    if (!(field_b4 < 0.001f) && !(field_b4 > 1.0f)) {
        CVector3 result;
        CVector3 end = worldVolume.GetEnd();
        CVector3 start = worldVolume.GetStart();
        result.x = (end.x - start.x) * field_b4 + start.x;
        result.y = (end.y - start.y) * field_b4 + start.y;
        result.z = (end.z - start.z) * field_b4 + start.z;
        localToWorld.SetPos(result);
    }
    spin = velocity;
    return 1;
}

void CThrownBullet::BeginUpdate(float dt) {
    lightVolumes.Update(dt);
    if (type == 1 || type == 2) CGrenadeResponseBehavior::UpdateGrenade(this);
    position = localToWorld.GetPos();
    switch (type) {
    case 1:
    case 2:
    case 4:
    case 5:
    case 7:
        if (!bit31 && !(sqrtf(velocity.LengthSquared()) <= 0.001f)) {
            CVector3 front(velocity);
            CVector3 right, up;
            Normalize(front);
            ((ISceneNode *)this)->GetRightward(right);
            SetCross(up, right, front);
            Normalize(up);
            SetCross(right, front, up);
            Normalize(right);
            localToWorld.SetFront(front);
            localToWorld.SetRight(right);
            localToWorld.SetUp(up);
        }
    case 0:
    case 6:
    case 8:
    case 9:
    case 10:
    case 11:
        break;
    default:
        DebugMsg("WARNING: Unknown thrown bullet type in BeginUpdate.  Type %d\n", type);
        break;
    }
    spin = velocity;
    field_180 = field_170;
    ForceUpdateProximityTriggerStatus(&scriptNode, true);
    if (!(field_b0 <= 0.0f)) {
        field_b0 -= dt;
        if (!(field_b0 >= 0.0f)) field_b0 = 0.0f;
    }
    field_b4 = 3.4028235e+38f;
}

void CThrownBullet::AttemptUpdate(float dt) {
    if (noCatch) return;
    field_b4 = 3.4028235e+38f;
    velocity = spin;
    if (bit29) velocity.z = dt * -0.002727675484f + velocity.z;
    CVector3 step;
    SetScaled(step, velocity, dt);
    float length = sqrtf(step.LengthSquared());
    SetScaled(field_170, field_190, length);
    field_170 += field_180;
    step += position;
    localToWorld.SetPos(step);
    worldVolume.Set(position, step);
    CVector3 low, high;
    worldVolume.CVolFiber::GetExtents(low, high);
    extentMinX->value = low.x;
    extentMinY->value = low.y;
    extentMaxX->value = high.x;
    extentMaxY->value = high.y;
}

void CThrownBullet::CreateExplosionEffect(const CMatrix &matrix, bool extra) {
    if (explosionParticleSystems[0]) {
        IParticleSystem *system = CPSManager::Create(explosionParticleSystems[0], true, (eParticleSystem)0);
        if (system) system->SetTMLocalToWorld(matrix);
    }
    if (explosionParticleSystems[1]) {
        IParticleSystem *system = CPSManager::Create(explosionParticleSystems[1], true, (eParticleSystem)0);
        if (system) system->SetTMLocalToWorld(matrix);
    }
    if (explosionParticleSystems[2]) {
        IParticleSystem *system = CPSManager::Create(explosionParticleSystems[2], true, (eParticleSystem)0);
        if (system) system->SetTMLocalToWorld(matrix);
    }
    if (extra && explosionParticleSystems[3]) {
        IParticleSystem *system = CPSManager::Create(explosionParticleSystems[3], true, (eParticleSystem)0);
        if (system) system->SetTMLocalToWorld(matrix);
    }
    CLight *light = CLight::Create(0x9bce1511);
    if (light) {
        CVector3 position = matrix.GetPos();
        CVector3 &p = position;
        p.z += 0.5f;
        light->SetPosition(position);
    }
}

// Inline here, though the class keeps an ordinary copy.
inline void SoundEvent::SetEmitter(SoundEmitter *p) { emitter = p; }

void CThrownBullet::CommitUpdate() {
    if (noCatch)
        return;
    switch (type) {
    case 1: case 2: case 4: case 5: case 7: case 9: case 10: case 11:
        if (!(field_b0 <= 0.0f) && (!explodeNow || caught)) {
            position = localToWorld.GetPos();
            spin = velocity;
            if (type != 4)
                bit29 = !bit31;
            bit31 = 0;
            bit30 = 0;
        } else {
            if (!caught) {
                CVector3 pos = localToWorld.GetPos();
                if (type != 5) {
                    CExplosion explosion(g_scene, pos, properties->blastRadius, 1.0f, GetDamage(),
                        (EScriptBulletType)GetScriptBulletType(), GetFiredBy(), false, true);
                }
                CMatrix matrix;
                matrix.BuildTrans(pos);
                CreateExplosionEffect(matrix, bit31);
                PositionSoundEmitter emitter;
                emitter.SetPosition(pos);
                SoundAliasEvent event;
                event.SetEmitter(&emitter);
                event.alias = GetStringCRC("Explo_Grenade");
                event.SendEvent();
                BSSendMessage(141, (BSObject *)GetScriptObject(), 0, 0, this);
            }
            MarkForDestruction(0);
        }
        break;
    case 0: case 6: case 8:
        if (!(field_b0 <= 0.0f) && (!explodeNow || caught)) {
            position = localToWorld.GetPos();
            spin = velocity;
        } else {
            CVector3 pos = localToWorld.GetPos();
            float speed = sqrtf(velocity.LengthSquared());
            if (!(speed <= 0.001f)) {
                CVector3 offset;
                SetScaled(offset, velocity, -0.05f / speed);
                pos += offset;
            }
            CExplosion explosion(g_scene, pos, properties->blastRadius, 1.0f, GetDamage(),
                (EScriptBulletType)GetScriptBulletType(), GetFiredBy(), false, true);
            CMatrix matrix;
            matrix.BuildTrans(pos);
            CreateExplosionEffect(matrix, field_b0 > 0.0f);
            PositionSoundEmitter emitter;
            emitter.SetPosition(pos);
            SoundAliasEvent event;
            event.SetEmitter(&emitter);
            event.alias = GetStringCRC("Explo_Bazooka");
            event.SendEvent();
            BSSendMessage(141, (BSObject *)GetScriptObject(), 0, 0, this);
            MarkForDestruction(0);
        }
        break;
    default:
        DebugMsg("WARNING: Unknown thrown bullet type in CommitUpdate.  Type %d\n", type);
        break;
    }
    if (light) {
        CMatrix matrix;
        GetTMLocalToWorld(matrix);
        light->SetTMLocalToWorld(matrix);
    }
}

EClsnId CThrownBullet::GetCollisionId() const { return collisionId; }

static inline int ViewOwner(CDrawContext &context) { return context.viewport->view; }

void CThrownBullet::Draw(CDrawContext &context) {
    if (g_bInMultiplayerMode && owner && owner->AsPlayerObject() &&
        ViewOwner(context) != owner->AsPlayerObject()->viewWord &&
        field_b0 > properties->fuseFrames - 2.0f)
        return;
    CStaticObject *object = 0;
    switch (type) {
    case 1:
    case 5:
        object = g_pStaticObjectGrenade;
        break;
    case 2:
        object = g_pStaticObjectStickGrenade;
        break;
    case 4:
        object = g_pStaticObjectKnife;
        break;
    case 7:
        object = g_pStaticObjectWrench;
        break;
    case 0:
    case 6:
    case 8:
    case 9:
    case 10:
    case 11:
        object = g_pStaticObjectBazooka;
        break;
    default:
        DebugMsg("WARNING: Unknown thrown bullet type in Draw.  Type %d\n", type);
        break;
    }
    if (object) {
        CMatrix world;
        CMatrix rotation;
        rotation.BuildRotX(field_170.x);
        RotateRoll(rotation, field_170.y);
        RotateYaw(rotation, field_170.z);
        MultiplyRows(world.row, rotation, localToWorld);
        CStaticMesh *mesh = (CStaticMesh *)object->model;
        if (mesh) {
            context.modelView = &world;
            mesh->Draw(context, 0, 3, (ERenderBins)4, (ERenderBins)9);
        }
    }
}

int CThrownBullet::IsVisible(CDrawContext &context) const { return worldVolume.CVolFiber::TestVisibility(context); }

int CThrownBullet::GetScriptBulletType() const {
    switch (type) {
    case 0:
    case 6:
    case 8:
    case 9:
    case 10:
    case 11:
        return 21;
    case 2:
    case 4:
    case 7:
        return 24;
    default:
        DebugMsg("WARNING: Unknown thrown bullet type in GetScriptBulletType.  Type %d\n", type);
    case 1:
    case 5:
        return 3;
    }
}

void CThrownBullet::Explode() { explodeNow = !caught; }

void CThrownBullet::SetDetonationTime(float time) {
    if (properties->IsTimed()) field_b0 = time;
}

void CThrownBullet::HandleBulletCollision(CBullet *bullet, const CCollision &) {
    if (bullet->AsProjectile()) Explode();
}

void CThrownBullet::Halt() {
    velocity.Zero();
    spin.Zero();
}

void CThrownBullet::ApplyForceTo(const CVector3 &direction, float amount) {
    float scale = amount * 0.001953125f;
    velocity = direction;
    float length = sqrtf(velocity.LengthSquared());
    if (length != 0.0f) velocity *= 1.0f / length;
    velocity *= properties->weight * scale;
    spin = velocity;
}

void CThrownBullet::SomebodyCaughtYou() {
    if (explodeNow) return;
    if (noCatch) return;
    explodeNow = 0;
    caught = 1;
    ((IDestructible *)this)->MarkForDestruction(0);
}

void CThrownBullet::EnterLightVolume(BPDLightVolume *volume) { lightVolumes.AddVolume(volume); }

void CThrownBullet::ExitLightVolume(BPDLightVolume *volume) { lightVolumes.RemoveVolume(volume); }

BPDLightVolume *CThrownBullet::GetLightVolume() { return lightVolumes.GetVolume(); }

void CThrownBullet::SetDamage(float damage) { properties->damage = damage; }

void CThrownBullet::SetBlastRadius(float radius) { properties->blastRadius = radius; }

void CThrownBullet::SetExplosionParticleSystem(unsigned long id, EXPLOSION_PARTICLE_TYPE type) { explosionParticleSystems[type] = id; }
