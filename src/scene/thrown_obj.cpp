// AI-assisted reconstruction from GR8E69 thrown_obj.cpp, with Medal of Honor: Frontline as a semantic reference. See
// docs/Bullets.md.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "GameObjects.h"
#include "Thrown.h"
#include "Bullet.h"
#include "BSGameObject.h"
#include "CDB.h"
#include "CQuaternion.h"
#include "IDestructible.h"
#include "SceneObjectDraw.h"
#include "ScriptTimers.h"
#include "Sphere.h"
#include "StaticMesh.h"

extern "C" float sqrtf(float);
class BSGO_Basic;
CVolSphere *AllocateSphereVolume();
void FreeSphereVolume(void *);
void ForceUpdateProximityTriggerStatus(BSGO_Basic *, bool);
void PlayImpactSound(unsigned short, unsigned short, const CVector3 &, bool);
void DeleteSpecialThrownObject(CThrownObject *);

static inline void SetScaled(CVector3 &r, const CVector3 &v, float s) { r.x = v.x * s; r.y = v.y * s; r.z = v.z * s; }
static inline void SetSum(CVector3 &r, const CVector3 &a, const CVector3 &b) { r.x = a.x + b.x; r.y = a.y + b.y; r.z = a.z + b.z; }
static inline void SetDiff(CVector3 &r, const CVector3 &a, const CVector3 &b) { r.x = a.x - b.x; r.y = a.y - b.y; r.z = a.z - b.z; }

CThrownObject::CThrownObject() {
    bits.deleted = 0;
    bits.marked = 0;
    definition = 0;
    rollOrientation.x = 0.0f;
    rollOrientation.y = 0.0f;
    rollOrientation.z = 0.0f;
    rollOrientation.w = 1.0f;
    drawArgument = 0;
}

CThrownObject::~CThrownObject() {}

void CThrownObject::Init() {
    CStaticObject::Init();
    lifetime = definition->data->lifetime->value;
    bits.unknown_28 = definition->data->recycled->value != 0;
    lastVelocity.Zero();
    stepVelocity.Zero();
    bits.inContact = 1;
    bits.touched = 0;
    bits.touched2 = 0;
    bits.deleted = 0;
    impactSound = 0;
    bits.marked = 0;
    state = -1;

    CVector3 right, up, front;
    model->GetBasis(right, up, front);
    float width = sqrtf(right.LengthSquared());
    float height = sqrtf(up.LengthSquared());
    float depth = sqrtf(front.LengthSquared());
    float radius = height;
    if (!(radius >= width))
        radius = width;
    if (!(depth >= radius))
        depth = radius;
    radius = depth;
    CVolSphere *local = AllocateSphereVolume();
    local->SetRadius(radius);
    CVector3 center;
    model->GetCenter(center);
    local->center = center;
    SetLocalBoundingVolume((ISceneNode::EVolumeType)3, local);
    SetLocalBoundingVolume((ISceneNode::EVolumeType)0, local);

    CVolSphere *world = AllocateSphereVolume();
    world->radius = local->radius;
    world->center = local->center;
    SetWorldBoundingVolume((ISceneNode::EVolumeType)3, world);
    SetWorldBoundingVolume((ISceneNode::EVolumeType)0, world);

    scriptNode.proximityData[1] = 0;
    scriptNode.proximityData[0] = 0;
    scriptNode.proximityData[3] = 0;
    scriptNode.proximityData[2] = 0;
    scriptNode.script = 0;
    scriptNode.sceneNode.Assign((ISceneNode *)this);
    pendingSound = 0;
    drawArgument = 0;
}

void CThrownObject::CleanUp() {
    CVolSphere *local = (CVolSphere *)GetLocalBoundingVolume((ISceneNode::EVolumeType)3);
    if (local) FreeSphereVolume(local);
    CVolSphere *world = (CVolSphere *)GetWorldBoundingVolume((ISceneNode::EVolumeType)3);
    if (world && world != local) FreeSphereVolume(world);
    localVolumeType0 = 0;
    worldVolumeType0 = 0;
}

static inline void SetNegated(CVector3 &r, const CVector3 &v) { r.x = -v.x; r.y = -v.y; r.z = -v.z; }
static inline float ContactDot(const CVector3 &a, const CVector3 &b) {
    float sum = a.x * b.x + a.y * b.y;
    sum += a.z * b.z;
    return sum;
}
void CThrownObject::OnCollision(const CCollision &collision) {
    bool first = collision.first == (void *)this;
    ISceneNode *other = (ISceneNode *)(collision.first != (void *)this ? collision.first : collision.second);
    if (state == -1) {
        if (!other->AsBullet()) {
            for (SClsnContact *contact = collision.contacts; contact; contact = contact->next) {
                CVector3 normal;
                if (first) {
                    SetNegated(normal, contact->normal);
                } else {
                    normal = contact->normal;
                }
                if (!(ContactDot(velocity, normal) >= 0.0f)) {
                    field_320 += normal;
                    bits.touched2 = 1;
                }
                if (!(contact->normal.z <= 0.7f)) {
                    bits.touched = 1;
                    if (pendingSound == 0 && other->AsWorldObject()) {
                        if (contact->feature) pendingSound = CSurfaceType::GetSoundIndex(((CDBTri *)contact->feature)->surface, ((CDBTri *)contact->feature)->flags != 0);
                        else pendingSound = 40;
                    }
                }
            }
        }
    } else if (state != 0) {
        if (state == 1 && (other->AsAnimObject() || other->AsPlayerObject())) {
            BSObject *self = (BSObject *)GetScriptObject();
            BSObjectTriggerEvent(self, 224, (void *)((ISceneNode *)other)->GetScriptObject(), 0, false);
            g_scene.ExcludeCollision(*this, *other, -1);
        } else {
            for (SClsnContact *contact = collision.contacts; contact; contact = contact->next) {
                if (!(contact->normal.z <= 0.7f)) {
                    bits.touched = 1;
                    if (state != 2) {
                        BSObjectTriggerEvent((BSObject *)GetScriptObject(), 225, 0, 0, false);
                        state = 2;
                    }
                    CVector3 zero(0.0f, 0.0f, 0.0f);
                    velocity = zero;
                    if (pendingSound == 0 && other->AsWorldObject()) {
                        if (contact->feature) pendingSound = CSurfaceType::GetSoundIndex(((CDBTri *)contact->feature)->surface, ((CDBTri *)contact->feature)->flags >= 0);
                        else pendingSound = 40;
                    }
                }
            }
        }
    }
}
void CThrownObject::UpdateCollisionVolumes() {
    if (worldVolumeType0) {
        worldVolumeType0->TransformedCopy(*localVolumeType0, transform);
        CVector3 low, high;
        worldVolumeType0->GetExtents(low, high);
        extentMinX->value = low.x;
        extentMinY->value = low.y;
        extentMaxX->value = high.x;
        extentMaxY->value = high.y;
    } else {
        CVector3 position;
        GetPosition(position);
        extentMinX->value = position.x;
        extentMinY->value = position.y;
        extentMaxX->value = position.x;
        extentMaxY->value = position.y;
    }
}

static inline float ConstrainDot(const CVector3 &a, const CVector3 &b) {
    float d = a.x * b.x;
    d += a.y * b.y;
    d += a.z * b.z;
    return d;
}


int CThrownObject::Constrain(float dt) {
    if (!(bits.touched2 && dt >= 1.0f)) return 1;

    float length = sqrtf(field_320.LengthSquared());
    if (length != 0.0f) field_320 *= 1.0f / length;
    CVector3 reflected(field_320);
    float projection = ConstrainDot(velocity, reflected);
    if (!(projection < 0.0f)) {
        bits.touched2 = 0;
        return 1;
    }
    reflected *= 2.0f * projection;
    velocity -= reflected;
    CVector3 normal, tangent;
    projection = ConstrainDot(field_320, velocity);
    SetScaled(normal, field_320, projection);
    SetDiff(tangent, velocity, normal);
    if (!impactSound || bits.touched)
        normal *= definition->data->restitution->value;
    if (!(ConstrainDot(normal, normal) >= 0.0001f))
        normal.Zero();
    if (bits.touched) {
        tangent *= 1.0f - definition->data->friction->value;
    } else if (!impactSound) {
        float scale = 1.0f - definition->data->friction->value;
        scale *= scale;
        scale *= scale;
        scale *= scale;
        tangent *= scale;
    }
    normal += tangent;
    velocity = normal;
    return 1;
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
void CThrownObject::Draw(CDrawContext &context) {
    CMatrix rotation;
    float minSpeed = definition->data->minRollSpeed->value;
    if (!(sqrtf(velocity.LengthSquared()) <= minSpeed)) {
        CVector3 up(0.0f, 0.0f, 1.0f);
        CVector3 axis;
        SetCross(axis, up, velocity);
        IVolume *sphere = localVolumeType0;
        float length = sqrtf(axis.LengthSquared());
        if (length != 0.0f) axis *= 1.0f / length;
        float radius;
        if (sphere) radius = sphere->GetRadius();
        else radius = 1.0f;
        rotation.BuildRot(axis, sqrtf(stepVelocity.LengthSquared()) / radius);
        CQuaternion turn;
        turn.SetFromMatrix(rotation);
        rollOrientation.Multiply(turn);
    }
    rollOrientation.GetMatrix(rotation);
    PostMultiply(rotation, transform);
    context.modelView = &rotation;
    ((DrawContextView &)context).owner = (CSoldierObject *)drawArgument;
    model->Draw(context, motionStart, 3, (ERenderBins)4, (ERenderBins)9);
    ((DrawContextView &)context).owner = 0;
}
void CThrownObject::BeginUpdate(float dt) {
    lightVolumes.Update(dt);
    animPosition = transform.GetPos();
    lastVelocity = velocity;
    ForceUpdateProximityTriggerStatus(&scriptNode, true);
    if (pendingSound > 0) {
        if (impactSound == 1) PlayImpactSound(*(unsigned short *)((char *)&pendingSound + 2), 4, animPosition, false);
        pendingSound = -1;
    }
    if (!(lifetime <= 0.0f) && state) {
        lifetime -= dt;
        if (!(lifetime >= 0.0f)) lifetime = 0.0f;
    }
}
void CThrownObject::AttemptUpdate(float dt) {
    if (bits.deleted) return;
    field_320.Zero();
    if (bits.inContact && state) velocity.z = lastVelocity.z + dt * -0.002727675484f;
    IVolume *volume = localVolumeType0;
    if (collisionId != -1) {
        float speed = sqrtf(velocity.LengthSquared());
        float limit = volume->GetRadius() * 2.0f;
        if (!(limit >= speed)) velocity *= limit / speed;
    }
    SetScaled(stepVelocity, velocity, dt);
    CVector3 next;
    SetSum(next, animPosition, stepVelocity);
    transform.SetPos(next);
    UpdateCollisionVolumes();
}
void CThrownObject::CommitUpdate() {
    if (bits.deleted) return;
    if (!(lifetime <= 0.0f)) {
        if (worldVolumeType3 != worldVolumeType0 && worldVolumeType3 && localVolumeType0)
            worldVolumeType3->TransformedCopy(*localVolumeType0, transform);
        animPosition = transform.GetPos();
        lastVelocity = velocity;
        if (bits.touched) bits.inContact = 0;
        else bits.inContact = 1;
        bits.touched = 0;
        bits.touched2 = 0;
    } else {
        ((ISubject *)this)->MarkForDestruction(0);
    }
}
void CThrownObject::HandleBulletCollision(CBullet *bullet, const CCollision &collision) {
    if (bullet->AsProjectile() && state == -1) {
        CVector3 impulse;
        bullet->GetVelocity(impulse);
        impulse *= definition->data->impulseScale->value;
        AddVelocity(impulse);
        SClsnContact *contact = collision.contacts;
        if (impactSound == 1) PlayImpactSound(1, 1, contact->position, false);
    }
}

void CThrownObject::SetVelocity(CVector3 &value) {
    velocity = value;
    LimitSpeed();
    lastVelocity = velocity;
}
void CThrownObject::AddVelocity(CVector3 &value) {
    velocity += value;
    LimitSpeed();
    lastVelocity = velocity;
}
void CThrownObject::LimitSpeed() {
    if (collisionId != -1) {
        IVolume *volume = localVolumeType0;
        float speed = sqrtf(velocity.LengthSquared());
        float limit = volume->GetRadius() * 2.0f;
        if (!(limit >= speed)) velocity *= limit / speed;
    }
}
void CThrownObject::MarkForDestruction(int delay) {
    if (!(thrownFlags & 0x4000000)) {
        CStaticObject::MarkForDestruction(delay);
        thrownFlags |= 0x4000000;
    }
}
void CThrownObject::Destroy() {
    thrownFlags &= ~0x4000000;
    DeleteSpecialThrownObject(this);
}
void CThrownObject::IGO_Recycle() { MarkForDestruction(1); }
int CThrownObject::GetObjectType() const { return 4; }
CThrownObject *CThrownObject::AsThrownObject() { return this; }
void CThrownObject::TranslateFromScript(const CVector3 &, const CVector3 &, EBSEventEnum) {}
void CThrownObject::RotateFromScript(const CVector3 &, const CVector3 &, EBSEventEnum) {}
void CThrownObject::ScaleFromScript(float, float, EBSEventEnum) {}
