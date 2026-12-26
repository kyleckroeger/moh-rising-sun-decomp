// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference; see
// docs/SceneObjects.md. Original source file: hierobject.cpp. Member names are descriptive.
#pragma implementation "HierObject.h"
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "Sphere.h"
#include "VolFrustum.h"
#include "SoldierHands.h"
#include "SceneObjects.h"
#include "CSGVolume.h"
#include "StaticObjectFactory.h"
#include "Volume.h"
#include "PlayerObject.h"
#include "StaticMesh.h"
#include "Box.h"
#include "BoxSetters.h"
#include "ObserverTypes.h"
#include "GameSettings.h"

extern "C" float sqrtf(float);

static inline bool IsHierarchyRoot(const CHierObject::HierFlags &flags) { return flags.root; }

static inline void SetScaled(CVector3 &out, const CVector3 &v, float scale) {
    out.x = v.x * scale;
    out.y = v.y * scale;
    out.z = v.z * scale;
}

static inline void Transform(CVector3 &out, const CMatrix &m, const CVector3 &p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

static inline void PostMultiply(CMatrix &m, const CMatrix &o) {
    CMatrix::s_TempMat = m;
    m.Multiply(CMatrix::s_TempMat, o);
}

static inline void SetSub(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
}

static inline void SetLerp(CVector3 &r, const CVector3 &a, const CVector3 &b, float t) {
    float fx = a.x, fy = a.y, fz = a.z;
    r.x = (b.x - fx) * t + fx;
    r.y = (b.y - fy) * t + fy;
    r.z = (b.z - fz) * t + fz;
}

static inline CVector3 KeyPosition(const MotionFrame *frames, int key) { return frames[key].position; }

static inline CQuaternion KeyRotation(const MotionFrame *frames, int key) { return frames[key].rotation; }

static inline void AddIfRoom(dwi::fast_vec<ISceneNode *> &list, ISceneNode *node) {
    if (list.size() < list.capacity)
        list.push_back(node);
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float sum = a.x * b.x + a.y * b.y;
    sum += a.z * b.z;
    return sum;
}

static inline float Length(const CVector3 &v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

CHierObject::CHierObject() {}
CHierObject::~CHierObject() {}

void CHierObject::Init(CHierObject *parent, int index, int parentIndex, int point, CVector3 &offset) {
    CStaticObject::Init();
    root = parent;
    hierFlags.root = this == parent;
    firstChild = 0;
    nextSibling = 0;
    hierFlags.collided = 0;
    hierFlags.disabled = 0;
    if (IsHierarchyRoot(hierFlags)) {
        for (int i = 19; i >= 0; --i)
            subObjects[i] = 0;
    }
    inheritedMatrix.Ident();
    treeIndex = index;
    if (!IsHierarchyRoot(hierFlags)) {
        CMatrix tmp;
        CMatrix &matrix = tmp;
        ((CHierObject *)parent->GetSubObject(parentIndex))->GetAttachPointMatrix(point, matrix);
        SetAttachPointMatrix(matrix);
        parent->AddObjectToTree(this, index, parentIndex);
    } else {
        attachPointMatrix.Ident();
    }
    attachOffset = offset;
    if (IsHierarchyRoot(hierFlags)) {
        subObjects[0] = this;
        csgVolume.Init(20, this);
    }
    touching.UseBuffer(touchingStorage, 32);
    for (int i = 1; i >= 0; --i)
        bulletDamage[i].minClass = -1;
}

void CHierObject::SetRotation(CQuaternion &rotation) { orientation = rotation; }
void CHierObject::GetRotation(CQuaternion &rotation) { rotation = orientation; }
CStaticObject *CHierObject::GetSubObject(int index) { return subObjects[index]; }

void CHierObject::GetAttachPointMatrix(int index, CMatrix &matrix) {
    FindAttachNode(index, &matrix);
}

void CHierObject::AddObjectToTree(CHierObject *object, int index, int parent) {
    subObjects[index] = object;
    subObjects[parent]->AddHierChild(object);
}

int CHierObject::RemoveObjectFromTree(CHierObject *object, int index) {
    if (hierFlags.root)
        subObjects[index] = 0;
    if (object == firstChild) {
        firstChild = object->nextSibling;
        return 1;
    }
    CHierObject *previous = 0;
    for (CHierObject *child = firstChild; child; child = child->nextSibling) {
        if (child == object) {
            previous->nextSibling = child->nextSibling;
            return 1;
        }
        if (child->RemoveObjectFromTree(object, index))
            return 1;
        previous = child;
    }
    return 0;
}

extern void FreeBoxVolume(void *);

void CHierObject::CleanUp() {
    CHierObject *child = firstChild;
    while (child) {
        CHierObject *next = child->nextSibling;
        child->CleanUp();
        child = next;
    }
    if (hierFlags.root)
        subObjects[0] = 0;
    else
        root->RemoveObjectFromTree(this, treeIndex);
    IVolume *local = worldVolumeType0;
    if (local && localVolumeType0 && local == worldVolumeType3 && local != localVolumeType0) {
        FreeBoxVolume(local);
        FreeBoxVolume(localVolumeType0);
    }
    CStaticObjectFactory::DeallocateStaticObject(this);
}

void CHierObject::AddHierChild(CHierObject *child) {
    if (firstChild)
        child->nextSibling = firstChild;
    firstChild = child;
}

void CHierObject::BeginUpdate(float dt) {
    if (!hierFlags.disabled)
        DoBeginUpdate(dt, 1);
}

void CHierObject::DoBeginUpdate(float dt, bool checkMounted) {
    if (checkMounted && hierFlags.mountedGun)
        return;
    AnimUpdate(dt);
    if (pathState > 1) {
        BeginPathMotionUpdate(dt);
    } else if (ScriptMoving() || ScriptRotating() || ScriptScaling()) {
        BeginScriptMotionUpdate(dt);
    } else if (flags.motionPlaying) {
        BeginAnimMotionUpdate(dt);
    } else {
        CMatrix *matrix = &transform;
        orientation.GetMatrix(*matrix);
        CMatrix *attach = &attachPointMatrix;
        matrix->SetPos(attachOffset);
        CMatrix *inherited = &inheritedMatrix;
        CMatrix::s_TempMat = *matrix;
        matrix->Multiply(CMatrix::s_TempMat, *attach);
        CMatrix::s_TempMat = *matrix;
        matrix->Multiply(CMatrix::s_TempMat, *inherited);
        IVolume *world = worldVolumeType0;
        if (world && localVolumeType0)
            world->TransformedCopy(*localVolumeType0, *matrix);
    }
    for (CHierObject *child = firstChild; child; child = child->nextSibling) {
        child->SetInheritedMatrix(transform);
        child->DoBeginUpdate(dt, 1);
        CStaticMesh *mesh = child->model;
        if (mesh)
            mesh->Update(dt);
    }
}

CVector3 CHierObject::GetWorldLinearVelocity() const {
    if (pathState > 1) {
        CVector3 pathVelocity;
        SetScaled(pathVelocity, transform.GetFront(), pathSpeed);
        return pathVelocity;
    }
    return velocity;
}

void CHierObject::AttemptUpdate(float dt) {
    AttemptUpdateFromMotion(dt);
    for (CHierObject *child = firstChild; child; child = child->nextSibling) {
        child->SetInheritedMatrix(transform);
        child->AttemptUpdate(dt);
    }
    AttemptUpdateOfAttachedObjects();
}

void CHierObject::AttemptUpdateFromMotion(float dt) {
    if (pathState > 1) {
        AttemptPathMotionUpdate(dt);
    } else if (ScriptMoving() || ScriptRotating() || ScriptScaling()) {
        AttemptScriptMotionUpdate(dt);
    } else if (flags.motionPlaying) {
        AttemptAnimMotionUpdate(dt);
    } else {
        CMatrix *matrix = &transform;
        orientation.GetMatrix(*matrix);
        CMatrix *attach = &attachPointMatrix;
        matrix->SetPos(attachOffset);
        CMatrix *inherited = &inheritedMatrix;
        CMatrix::s_TempMat = *matrix;
        matrix->Multiply(CMatrix::s_TempMat, *attach);
        CMatrix::s_TempMat = *matrix;
        matrix->Multiply(CMatrix::s_TempMat, *inherited);
    }
}

void CHierObject::AttemptUpdateOfAttachedObjects() {
    UpdateAttachedObjects();
    if (hierFlags.mountedGun)
        g_scene.GetPlayer(0)->SetPlayersMountedMGPositions(&transform);
    if (hierFlags.root) {
        CVector3 min, max;
        csgVolume.CCSGVolume::GetExtents(min, max);
        extentMinX->value = min.x;
        extentMinY->value = min.y;
        extentMaxX->value = max.x;
        extentMaxY->value = max.y;
    }
}

void CHierObject::CommitUpdate() {
    IVolume *world = worldVolumeType3;
    if (world != worldVolumeType0)
        world->TransformedCopy(*localVolumeType0, transform);
    if (pathState > 1) {
        CommitPathMotionUpdate();
        attachOffset = transform.GetPos();
        orientation.SetFromMatrix(transform);
    } else if (ScriptMoving() || ScriptRotating() || ScriptScaling()) {
        CommitScriptMotionUpdate();
    } else if (flags.motionPlaying) {
        CommitAnimMotionUpdate();
    }
    for (CHierObject *child = firstChild; child; child = child->nextSibling)
        child->CommitUpdate();
    hierFlags.collided = 0;
}

void CHierObject::BeginScriptMotionUpdate(float) {
    if (flags.scriptMoving && !(scriptMoveTime > 0.0f)) {
        TriggerScriptEvent((unsigned short)scriptMoveEvent, (void *)treeIndex, 0);
        scriptMoveTime = 0.0f;
        flags.scriptMoving = 0;
        velocity.Zero();
    }
    if (flags.scriptRotating) {
        orientation.Normalize();
        if (!(scriptRotateTime > 0.0f)) {
            TriggerScriptEvent((unsigned short)scriptRotateEvent, (void *)treeIndex, 0);
            scriptRotateTime = 0.0f;
            flags.scriptRotating = 0;
            scriptRotationDelta.Set(0.0f, 0.0f, 0.0f, 1.0f);
        }
    }
}

void CHierObject::AttemptScriptMotionUpdate(float dt) {
    float moveStep = dt;
    if (flags.scriptRotating) {
        if (!(dt <= scriptRotateTime))
            dt = scriptRotateTime;
        if (!(dt >= 1.0f)) {
            CQuaternion identity;
            CQuaternion &q = identity;
            q.w = 1.0f;
            q.x = 0.0f;
            q.y = 0.0f;
            q.z = 0.0f;
            scriptTargetOrientation.Slerp(scriptRotationDelta, q, dt);
        } else {
            scriptTargetOrientation = scriptRotationDelta;
        }
        scriptTargetOrientation.Multiply(orientation);
    } else {
        scriptTargetOrientation = orientation;
    }
    scriptTargetOrientation.GetMatrix(transform);
    if (flags.scriptMoving) {
        if (!(moveStep <= scriptMoveTime))
            moveStep = scriptMoveTime;
        SetScaled(attachDelta, velocity, moveStep);
        ::Transform(attachDelta, transform, attachDelta);
    } else {
        attachDelta.Zero();
    }
    transform.SetPos(attachDelta);
    transform.Translate(attachOffset);
    PostMultiply(transform, attachPointMatrix);
    PostMultiply(transform, inheritedMatrix);
    scriptMoveStep = moveStep;
    scriptRotateStep = dt;
    if (worldVolumeType0 && localVolumeType0)
        worldVolumeType0->TransformedCopy(*localVolumeType0, transform);
}

void CHierObject::CommitScriptMotionUpdate() {
    if (flags.scriptMoving) {
        float time = scriptMoveTime -= scriptMoveStep;
        if (!(time >= 0.0f))
            time = 0.0f;
        scriptMoveTime = time;
        attachOffset += attachDelta;
    }
    if (flags.scriptRotating) {
        orientation = scriptTargetOrientation;
        float time = scriptRotateTime -= scriptRotateStep;
        if (!(time >= 0.0f))
            time = 0.0f;
        scriptRotateTime = time;
    }
}

void CHierObject::BeginAnimMotionUpdate(float dt) {
    if (motionLoop != 0 && motionRate != 0.0f) {
        animPosition = attachOffset;
        animOrientation = orientation;
        motionKeyTime += dt;
        float rate = motionRate;
        if (!(motionKeyTime < rate)) {
            do {
                motionKeyTime -= rate;
                motionTimer++;
            } while (motionKeyTime >= rate);
        }
        int next = motionTimer + 1;
        if (motionKey) {
            if (next >= motionKey)
                next = motionKey - 1;
            if (motionTimer >= motionKey) {
                if (motionPlayEvent != -1) {
                    TriggerScriptEvent((unsigned short)motionPlayEvent, 0, 0);
                    motionPlayEvent = -1;
                }
                flags.motionPlaying = 0;
                dumpAge = 0.0f;
                motionTimer = motionKey - 1;
            }
        } else {
            motionTimer %= motionLoop;
            next %= motionLoop;
        }
        CVector3 from = KeyPosition(motionFrames, motionTimer);
        CVector3 to = KeyPosition(motionFrames, next);
        CVector3 pos;
        if (motionSpeedKey != motionTimer) {
            CVector3 delta;
            SetSub(delta, to, from);
            dumpAge = sqrtf(delta.LengthSquared()) * (60.0f / motionRate);
            motionSpeedKey = motionTimer;
        }
        float t = motionKeyTime / motionRate;
        if (!(t >= 0.0f))
            t = 0.0f;
        if (!(t <= 1.0f))
            t = 1.0f;
        SetLerp(pos, from, to, t);
        CQuaternion current = KeyRotation(motionFrames, motionTimer);
        CQuaternion target = KeyRotation(motionFrames, next);
        CQuaternion rotation;
        rotation.Slerp(target, current, t);
        if (flags.hasMotion) {
            motionStartOrientation.Rotate(pos, pos);
            pos += motionStartPosition;
            rotation.Multiply(motionStartOrientation);
        }
        SetSub(velocity, pos, animPosition);
        float scale = 1.0f / dt;
        motionResetOrientation = rotation;
        velocity *= scale;
        motionSampleRate = scale;
    }
}

void CHierObject::AttemptAnimMotionUpdate(float dt) {
    if (motionLoop != 0 && motionRate != 0.0f) {
        SetScaled(attachDelta, velocity, dt);
        CQuaternion rotation;
        rotation.Slerp(motionResetOrientation, animOrientation, dt * motionSampleRate);
        scriptTargetOrientation = rotation;
        rotation.GetMatrix(transform);
        if (flags.hasMotion)
            ::Transform(attachDelta, transform, attachDelta);
        transform.SetPos(animPosition);
        transform.Translate(attachDelta);
        PostMultiply(transform, attachPointMatrix);
        PostMultiply(transform, inheritedMatrix);
    }
    if (worldVolumeType0 && localVolumeType0)
        worldVolumeType0->TransformedCopy(*localVolumeType0, transform);
}

void CHierObject::CommitAnimMotionUpdate() {
    if (motionLoop != 0 && motionRate != 0.0f) {
        orientation = scriptTargetOrientation;
        attachOffset += attachDelta;
        animPosition = attachOffset;
        animOrientation = orientation;
    }
}

int CHierObject::SetHierCollisionState(int index) {
    if (index == treeIndex) {
        hierFlags.collided = 1;
        return 1;
    }
    for (CHierObject *child = firstChild; child; child = child->nextSibling) {
        if (child->SetHierCollisionState(index)) {
            hierFlags.collided = 1;
            return 1;
        }
    }
    return 0;
}

void CHierObject::CollisionResetMovement() {
    scriptMoveStep = 0.0f;
    scriptRotateStep = 0.0f;
    scriptTargetOrientation = orientation;
    attachDelta.Zero();
    if (pathState > 1) {
        transform.SetPos(pathPosition);
        pathPreviousSpeed = 0.0f;
        pathSpeed = 0.0f;
    } else if (ScriptMoving() || ScriptRotating()) {
        CMatrix *matrix = &transform;
        orientation.GetMatrix(*matrix);
        CMatrix *attach = &attachPointMatrix;
        matrix->Translate(attachOffset);
        CMatrix *inherited = &inheritedMatrix;
        CMatrix::s_TempMat = *matrix;
        matrix->Multiply(CMatrix::s_TempMat, *attach);
        CMatrix::s_TempMat = *matrix;
        matrix->Multiply(CMatrix::s_TempMat, *inherited);
    } else if (flags.motionPlaying) {
        velocity.Zero();
        motionResetOrientation = animOrientation;
    }
}

void CHierObject::OnCollision(const CCollision &collision) {
    if (hierFlags.disabled)
        return;
    ISceneNode *other = (ISceneNode *)(collision.first != (void *)this ? collision.first : collision.second);
    if (other->AsBullet())
        return;
    if (hierFlags.root) {
        for (SClsnContact *contact = collision.contacts; contact; contact = contact->next)
            SetHierCollisionState(contact->feature);
        AttemptCollisionDamage(collision);
    }
    if (hierFlags.collided) {
        if (hierFlags.root && other->AsPlayerObject()) {
            CVector3 contactPosition, otherPosition, push, normal;
            contactPosition = collision.contacts->position;
            other->GetPosition(otherPosition);
            SetSub(push, contactPosition, otherPosition);
            Normalize(push);
            if (pathState > 1) {
                SetSub(normal, transform.GetPos(), pathPosition);
                Normalize(normal);
            } else if (ScriptMoving() || ScriptRotating() || ScriptScaling()) {
                CVector3 local;
                CMatrix inverse;
                inverse.FastInverse(transform);
                ::Transform(local, inverse, contactPosition);
                orientation.GetMatrix(inverse);
                inverse.SetPos(pathPosition);
                ::Transform(local, inverse, local);
                SetSub(normal, contactPosition, local);
                Normalize(normal);
            }
            if (!(Dot(push, normal) >= 0.0f)) {
                CollisionResetMovement();
                for (CHierObject *child = firstChild; child; child = child->nextSibling) {
                    child->SetInheritedMatrix(transform);
                    child->OnCollision(collision);
                }
            }
            hierFlags.collided = 0;
            return;
        }
        for (SClsnContact *contact = collision.contacts; contact; contact = contact->next)
            AddIfRoom(touching, (ISceneNode *)other->AsAnimObject());
    }
    for (CHierObject *child = firstChild; child; child = child->nextSibling)
        child->OnCollision(collision);
}

IVolume *CHierObject::GetSubVolume(int index) const {
    if (hierFlags.root && index > 0) {
        CHierObject *object = subObjects[index];
        if (object)
            return object->GetSubVolume(index);
        return 0;
    }
    return worldVolumeType0;
}

IVolume *CHierObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        if (hierFlags.root)
            return (IVolume *)&csgVolume;
        return worldVolumeType0;
    case 0:
    case 1:
    case 2:
        if (hierFlags.root)
            return (IVolume *)&csgVolume;
        return worldVolumeType0;
    case 4:
        return 0;
    }
    return 0;
}

void CHierObject::SetInheritedMatrix(CMatrix &matrix) { inheritedMatrix = matrix; }
void CHierObject::SetAttachPointMatrix(CMatrix &matrix) { attachPointMatrix = matrix; }
int CHierObject::IsVisible(CDrawContext &) const { return 1; }

void CHierObject::Draw(CDrawContext &context) {
    CStaticObject::Draw(context);
    for (CHierObject *child = firstChild; child; child = child->nextSibling)
        child->Draw(context);
}

void CHierObject::SwapOut(CStaticMesh *mesh, MotionData *motion) {
    model = mesh;
    if (motion) {
        CStaticAnimMesh *anim = (CStaticAnimMesh *)mesh;
        motionFrameCount = anim->GetNumFrames();
        motionSpeed = anim->GetTicksPerFrame();
        motionLoop = motion->loop;
        motionRate = motion->rate;
        flags.hasMotion = motion->hasMotion != 0;
        motionFrames = motion->frames;
    } else {
        motionFrameCount = 0;
        motionSpeed = 0;
        motionLoop = 0;
        motionRate = 0.0f;
        flags.hasMotion = 0;
        motionFrames = 0;
    }
    CVector3 x, y, z, center;
    model->GetBasis(x, y, z);
    model->GetCenter(center);
    CVolBox *box = (CVolBox *)localVolumeType0;
    if (root->AsHierTankObject()) {
        // The compiler keeps the call; -ffast-math folds the zero product away.
        center.x += 0.0f * Length(x);
        center.y += 0.1f * Length(z);
        center.z += -0.1f * Length(y);
        box->SetWidth(1.6f * Length(x));
        box->SetHeight(1.7f * Length(z));
        box->SetDepth(1.4f * Length(y));
    } else {
        box->SetWidth(2.0f * Length(x));
        box->SetHeight(2.0f * Length(z));
        box->SetDepth(2.0f * Length(y));
    }
    Normalize(x);
    Normalize(y);
    Normalize(z);
    box->SetBasis(x, y, z);
    box->SetCenter(center);
}

BPDLightVolume *CHierObject::GetLightVolume() {
    if (hierFlags.root)
        return lightVolumes.GetVolume();
    return root->GetLightVolume();
}

void CHierObject::StartMotionPlayback(int start, int end, EBSEventEnum event) {
    if (motionFrames) {
        if (start < 0)
            start = 0;
        if (start >= motionLoop)
            start = motionLoop - 1;
        if (end < 0)
            end = 0;
        if (end >= motionLoop)
            end = motionLoop;
        motionPlayStart = start;
        motionTimer = start;
        motionKey = end;
        motionPlayEvent = event;
        motionStartOrientation = orientation;
        motionStartPosition = attachOffset;
        flags.motionPlaying = 1;
    }
}

void CHierObject::ModifyMotionData(MotionData *data) {
    if (data) {
        int frameCount = data->loop;
        motionLoop = frameCount;
        motionRate = (float)data->rate;
        bool hasMotion = true;
        if (!data->hasMotion)
            hasMotion = false;
        flags.hasMotion = hasMotion;
        MotionFrame *frames = data->frames;
        motionFrames = frames;
        motionTimer = 0;
        motionKey = 0;
        if (dumpAge != 0.0f) {
            int last;
            if (frameCount <= 8)
                last = frameCount - 1;
            else
                last = 9;
            CVector3 start = KeyPosition(frames, 0);
            CVector3 end = KeyPosition(frames, last);
            CVector3 delta;
            SetSub(delta, end, start);
            float length = sqrtf(delta.LengthSquared());
            motionRate *= length * (60.0f / (motionRate * (float)(last + 1))) / dumpAge;
        }
    } else {
        motionFrameCount = 0;
        motionSpeed = 0;
        motionLoop = 0;
        motionRate = 0.0f;
        flags.hasMotion = 0;
        motionFrames = 0;
    }
}

void CHierObject::RegisterBulletDamage(int index, int minClass, int maxClass, float multiplier) {
    if (index > 0) {
        ((CHierObject *)GetSubObject(index))->RegisterBulletDamage(0, minClass, maxClass, multiplier);
        return;
    }
    for (int i = 0; i <= 1; i++) {
        int used = bulletDamage[i].minClass != -1;
        if (!used) {
            bulletDamage[i].minClass = minClass;
            bulletDamage[i].maxClass = maxClass;
            bulletDamage[i].multiplier = multiplier;
            return;
        }
    }
}

float CHierObject::GetBulletDamageMultiplierByClass(int index, int bulletClass) {
    if (index > 0)
        return ((CHierObject *)GetSubObject(index))->GetBulletDamageMultiplierByClass(0, bulletClass);
    for (int i = 0; i <= 1; i++) {
        if (bulletClass >= bulletDamage[i].minClass && bulletClass <= bulletDamage[i].maxClass)
            return bulletDamage[i].multiplier;
    }
    return 0.0f;
}

void CHierObject::SerializeSaveData() {
    CVector3 position;
    CVector3 *savedPosition = &position;
    CQuaternion rotation;
    GetPosition(*savedPosition);
    GetRotation(rotation);
    g_GameSettings.SerializeValue(*savedPosition);
    g_GameSettings.SerializeValue(rotation);
    SetPosition(*savedPosition);
    SetRotation(rotation);
    if (g_GameSettings.SerializingIn())
        attachOffset = *savedPosition;
}

int CHierObject::GetObjectType() const { return 8; }
CHierObject *CHierObject::AsHierObject() { return this; }
const CHierObject *CHierObject::AsHierObject() const { return this; }
int CHierObject::SetAnimationState(const char *, int) { return 0; }
