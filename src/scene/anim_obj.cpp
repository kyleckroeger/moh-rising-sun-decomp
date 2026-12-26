// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference; see
// docs/SceneObjects.md. Original source file: anim_obj.cpp.
#include "profile.h"
#include <map>
#include "EAGLGCBuffer.h"
#include "EAGLDrawObject.h"
#include "MorphNames.h"
#include "DwiContainers.h"
#include "CRC.h"
#include "GameObjects.h"
#include "SkinMaterialVariables.h"
#include "SceneObjects.h"
#include "CharacterShadow.h"
#include "WorldObject.h"
#include "EAGLViewPort.h"
#include "../game-containers/TargetTypes.h"
#include "EAGLTransform.h"
#include "HitByBulletInfo.h"
#include "AnimatedVolume.h"
#include "SceneNode.h"
#include "DrawContext.h"
#include "StaticMesh.h"
#include "Light.h"
#include "ObserverTypes.h"
#include "ScriptRuntime.h"
#include "AnimObjectFactory.h"
#include "Bullet.h"
#include "PlayerObject.h"
#include "Camera.h"
#include "PlayerWeaponObject.h"
#include "GameSettings.h"
#include "ScriptTimers.h"
#include "Volume.h"
#include "SoundControls.h"
#include "Fiber.h"
#include "CQuaternion.h"
#include "Sphere.h"
#include <math.h>
#include "IVolume.h"
#include "BasisRotation.h"
#include "Shell.h"

extern int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);
extern "C" float atan2f(float, float);
extern void FreeSphereVolume(void *);
extern "C" float sqrtf(float);
void DebugMsg(const char *, ...);
void *BSEventGetEventMemoryBlock(unsigned int);
extern "C" int sprintf(char *, const char *, ...);
extern int g_bInMultiplayerMode;
extern int g_bCoopMultiplayer;

static inline void Transform(CVector3 &out, const CMatrix &m, const CVector3 &p) {
    CVector3 r;
    r.x = p.x * m.row[0].x + p.y * m.row[1].x + p.z * m.row[2].x + m.row[3].x;
    r.y = p.x * m.row[0].y + p.y * m.row[1].y + p.z * m.row[2].y + m.row[3].y;
    r.z = p.x * m.row[0].z + p.y * m.row[1].z + p.z * m.row[2].z + m.row[3].z;
    out = r;
}

static inline float PathTurn(float turn, const float &time) {
    float low = -3.14159274f, high = 3.14159274f;
    if (!(turn <= high)) {
        do {
            turn -= 6.28318548f;
        } while (turn > high);
    }
    if (!(turn >= low)) {
        do {
            turn += 6.28318548f;
        } while (turn < low);
    }
    if (turn > time * 6.28318548f)
        turn = time * 6.28318548f;
    else if (!(turn >= time * -6.28318548f))
        turn = time * -6.28318548f;
    return turn;
}

static inline void SetScaled(CVector3 &r, const CVector3 &v, float s) {
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
}

static inline float Dot(const CVector3 &a, const CVector3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

static inline void SetLerp(CVector3 &r, const CVector3 &a, const CVector3 &b, float t) {
    float ax = a.x, ay = a.y, az = a.z;
    r.x = (b.x - ax) * t + ax;
    r.y = (b.y - ay) * t + ay;
    r.z = (b.z - az) * t + az;
}

static inline void PostMultiply(CMatrix &m, const CMatrix &o) {
    CMatrix::s_TempMat = m;
    m.Multiply(CMatrix::s_TempMat, o);
}

static inline void ScaleRows(CMatrix &m, float s) {
    m.row[0].x *= s;
    m.row[0].y *= s;
    m.row[0].z *= s;
    m.row[1].x *= s;
    m.row[1].y *= s;
    m.row[1].z *= s;
    m.row[2].x *= s;
    m.row[2].y *= s;
    m.row[2].z *= s;
    m.row[3].x *= s;
    m.row[3].y *= s;
    m.row[3].z *= s;
}

static inline void GetSphereCenter(COORD3 &center, const EAGL::Model &model) {
    center.x = model.boundCenter.x;
    center.y = model.boundCenter.y;
    center.z = model.boundCenter.z;
}

void CAnimObject::InitClass(CScreen *) { CCharacterShadow::InitClass(); }

CAnimObject::CAnimObject() : scale(1.0f), choreographer(this) {
    stateDone = 1;
    poseEvaluated = 0;
    animatedVolume = 0;
}

void CAnimObject::Init() {
    AO_OpcodeHandler *handler = &opcodeHandler;
    handler->owner = this;
    previousAnim = 0;
    nextAnim = 0;
    animatedVolume = 0;
    transform.Ident();
    velocity.Zero();
    previousPosition.Zero();
    animMove.Zero();
    yaw = 0.0f;
    attachBlend = -1.0f;
    localVolumeType3 = 0;
    localVolumeType0 = 0;
    worldVolumeType3 = 0;
    worldVolumeType0 = 0;
    collisionId = (EClsnId)-1;
    script = 0;
    attached = 0;
    attachedToLocation = 0;
    allowAnimationTranslation = 1;
    weakNode.Assign(0);
    moveTargetPending = 0;
    gravity = 1;
    groundCheck = 0;
    fallStarted = 0;
    hurtling = 0;
    onGround = 1;
    groundSound = 40;
    choreographer.SetOpcodeHandler(handler);
    animCallback = -1;
    pendingCallback = -1;
    poseEvaluated = 0;
    stateName = 0;
    locomotionType = 0;
    stateDone = 1;
}

void CAnimObject::OnCycleEnd() {
    BSObjectTriggerEvent(GetScriptObject(), 27, 0, 0, 0);
}

void CAnimObject::MoveTo(const CVector3 &target, float speed) {
    if (hurtling)
        return;
    if (allowAnimationTranslation) {
        CMatrix rotation;
        CMatrix *r = &rotation;
        rotation.BuildRotZ(yaw);
        CVector3 world;
        ::Transform(world, *r, target);
        if (gravity) {
            velocity.x = world.x;
            velocity.y = world.y;
        } else {
            velocity = world;
        }
    }
    yawRate = speed;
}

void CAnimObject::MoveTo(const COORD3 &target, float speed) { MoveTo(*(const CVector3 *)&target, speed); }

void CAnimObject::SetAnimCallback(EAnimCallback callback) {
    pendingCallback = callback;
    if (callback == -1)
        animCallback = callback;
}

void CAnimObject::StartAnimCallback(const float &time) {
    int pending = pendingCallback;
    if (pending == -1)
        return;
    pendingCallback = -1;
    animCallback = pending;
    if (pending == 2) {
        callbackStart = time;
        callbackLast = time;
    }
}

void CAnimObject::UpdateAnimCallback(const float &time) {
    switch (animCallback) {
    case 0:
        Pathing_cb(time);
        break;
    case 1:
        PathingFacing_cb(time);
        break;
    case 2:
        Adjusting_cb(time);
        break;
    case 3:
        TrackTarget_cb(time);
        break;
    }
}

CAnimObject::LocomotionType CAnimObject::DetermineLocomotionType(float angle, LocomotionType current) {
    float degrees = angle * 57.2957763671875f;
    switch (current) {
    case 0:
        if (!(degrees <= -60.0f) && !(degrees >= 60.0f))
            return (LocomotionType)0;
        break;
    case 3:
        if (!(degrees <= -150.0f) && !(degrees >= -30.0f))
            return (LocomotionType)3;
        break;
    case 2:
        if (!(degrees <= 30.0f) && !(degrees >= 150.0f))
            return (LocomotionType)2;
        break;
    case 1:
        if (!(degrees <= 120.0f) && !(degrees >= -120.0f))
            return (LocomotionType)1;
        break;
    }
    if (!(degrees <= -45.0f) && degrees < 45.0f)
        return (LocomotionType)0;
    if (!(degrees <= -135.0f) && degrees < -45.0f)
        return (LocomotionType)3;
    if (!(degrees <= 45.0f) && degrees < 135.0f)
        return (LocomotionType)2;
    return (LocomotionType)1;
}

void CAnimObject::Pathing_cb(const float &time) {
    if (moveTargetPending && !animTurned) {
        moveTarget -= transform.GetPos();
        yawRate = PathTurn(atan2f(-moveTarget.x, moveTarget.y) - yaw, time);
    }
    moveTargetPending = 0;
}

void CAnimObject::PathingFacing_cb(const float &time) {
    if (moveTargetPending && !animTurned) {
        moveTarget -= transform.GetPos();
        float heading = atan2f(-moveTarget.x, moveTarget.y);
        float facing = 0.0f;
        if (locomotionType == 0)
            facing = yaw;
        else if (locomotionType == 1)
            facing = yaw - 3.14159274f;
        else if (locomotionType == 2)
            facing = yaw + 1.57079637f;
        else if (locomotionType == 3)
            facing = yaw - 1.57079637f;
        yawRate = PathTurn(heading - facing, time);
    }
    moveTargetPending = 0;
}

void CAnimObject::Adjusting_cb(const float &time) {
    CVector3 offset(adjustTarget);
    float turn = adjustValue - yawCopy;
    offset -= previousPosition;
    float low = -3.1415927410125732f, high = 3.1415927410125732f;
    if (!(turn <= high)) {
        do {
            turn -= 6.2831854820251465f;
        } while (turn > high);
    }
    if (!(turn >= low)) {
        do {
            turn += 6.2831854820251465f;
        } while (turn < low);
    }
    float remaining = callbackLast;
    if (!(remaining <= 0.0f)) {
        float step = time;
        if (!(step <= remaining))
            step = remaining;
        float left = remaining - step;
        callbackLast = left;
        float share = left / callbackStart;
        animMoveScale = share;
        float scale = (1.0f - share) * (step / remaining);
        SetScaled(animMove, offset, scale);
        if (adjustBlend)
            yawRate = turn * scale;
    } else {
        animMoveScale = 0.0f;
        animMove = offset;
        if (adjustBlend)
            yawRate = turn;
        animCallback = -1;
    }
}

void CAnimObject::TrackTarget_cb(const float &) {
    if (weakNode) {
        CVector3 position;
        weakNode->GetPosition(position);
        position -= transform.GetPos();
        float turn = atan2f(-position.x, position.y) - yaw;
        float low = -3.1415927410125732f, high = 3.1415927410125732f;
        if (!(turn <= high)) {
            do {
                turn -= 6.2831854820251465f;
            } while (turn > high);
        }
        if (!(turn >= low)) {
            do {
                turn += 6.2831854820251465f;
            } while (turn < low);
        }
        yawRate = turn;
    }
}

void CAnimObject::BindMesh(EALA::Resource::Pointer<EALA::Character::Mesh> value) { mesh = value; }

void CAnimObject::BindLocationCollision(EALA::Character::CollisionData *data) {
    if (animatedVolume)
        animatedVolume->Set(data);
}

CAnimObject::~CAnimObject() {}

void CAnimObject::CleanUp() {
    if (localVolumeType0) {
        FreeSphereVolume(localVolumeType0);
        localVolumeType0 = 0;
    }
    if (worldVolumeType0) {
        FreeSphereVolume(worldVolumeType0);
        worldVolumeType0 = 0;
    }
}

int CAnimObject::SetAnimationState(const char *name, int value) {
    if (!name)
        return 1;
    stateTask.event = value;
    stateTask.owner = this;
    choreographer.SetState(name, &stateTask, 0.25f, 0);
    stateName = name;
    return 0;
}

int CAnimObject::SetAnimationState(const char *name, EALA::Task *task) {
    if (!name)
        return 1;
    choreographer.SetState(name, task, 0.25f, 0);
    return 0;
}

void CAnimObject::UpdateAnimation(float dt) {
    animTurned = 0;
    yawRate = 0.0f;
    animMove.Zero();
    int done = 1;
    animMoveScale = 1.0f;
    choreographer.EvalPose(dt * 0.0166666675f);
    float inverse = 1.0f / dt;
    animMoved = 0;
    poseEvaluated = done;
    if (!hurtling && !hurtlingBlocked) {
        float s = scale;
        velocity.x = (animMoveScale * velocity.x + animMove.x) * s * inverse;
        velocity.y = (animMoveScale * velocity.y + animMove.y) * s * inverse;
        if (!gravity)
            velocity.z = velocity.z * s * inverse;
        animMoved = done;
    } else if (hurtlingBlocked) {
        velocity.Zero();
    }
    yawRate *= inverse;
    if (animatedVolume)
        animatedVolume->collisionFlag = 0;
    CVector3 min, max;
    skeleton.GetBoundingVolume(*(COORD3 *)&min, *(COORD3 *)&max);
    float s = scale;
    min *= s;
    max *= s;
    UpdateLocalBoundingVolume((ISceneNode::EVolumeType)3, min, max);
}

void CAnimObject::SetMoveTarget(const CVector3 &target) {
    moveTarget = target;
    moveTargetPending = 1;
    if (animCallback == 1) {
        CVector3 direction(moveTarget);
        direction -= transform.GetPos();
        float heading = atan2f(-direction.x, direction.y);
        CAIObject *ai = GetAIObject();
        float turn;
        if (ai && ai->targeting.HasValidTarget()) {
            direction = ai->targeting.GetTarget().GetPosition();
            direction -= transform.GetPos();
            turn = heading - atan2f(-direction.x, direction.y);
            float low = -3.1415927410125732f, high = 3.1415927410125732f;
            if (!(turn <= high)) {
                do {
                    turn -= 6.2831854820251465f;
                } while (turn > high);
            }
            if (!(turn >= low)) {
                do {
                    turn += 6.2831854820251465f;
                } while (turn < low);
            }
        } else {
            turn = heading - yaw;
            float low = -3.1415927410125732f, high = 3.1415927410125732f;
            if (!(turn <= high)) {
                do {
                    turn -= 6.2831854820251465f;
                } while (turn > high);
            }
            if (!(turn >= low)) {
                do {
                    turn += 6.2831854820251465f;
                } while (turn < low);
            }
        }
        LocomotionType type = DetermineLocomotionType(turn, (LocomotionType)locomotionType);
        if (type != locomotionType) {
            locomotionType = type;
            SetAnimationState(stateName, stateTask.event);
        }
    } else {
        locomotionType = 0;
    }
}

// The sphere is visible when any of its distances to the near plane and the four side planes
// is within the radius. The out parameter gets the view depth.
int CAnimObject::ClipSphere(const MATRIX4 &matrix, const COORD3 &center, float nearClip, float radius, float &depth) {
    COORD3 p;
    EAGL::Transform view;
    EAGL::Transform *transform = &view;
    transform->BuildMatrix(&matrix);
    transform->TransformPoint(center, p);
    depth = p.z;
    float d = p.z - nearClip;
    if (!(d < -radius) && d <= radius)
        return 1;
    float slope = EAGL::ViewPort::gpProjectionMatrix->m[0][0];
    float scale = 1.0f / sqrtf(slope * slope + 1.0f);
    d = scale * (slope * p.x - p.z);
    if (!(d < -radius) && d <= radius)
        return 1;
    d = scale * (-slope * p.x - p.z);
    if (!(d < -radius) && d <= radius)
        return 1;
    slope = EAGL::ViewPort::gpProjectionMatrix->m[1][1];
    scale = 1.0f / sqrtf(slope * slope + 1.0f);
    d = scale * (slope * p.y - p.z);
    if (!(d < -radius) && !(d > radius))
        return 1;
    d = scale * (-slope * p.y - p.z);
    if (!(d < -radius) && d <= radius)
        return 1;
    return 0;
}

void CAnimObject::Draw(CDrawContext &context) {
    if (!poseEvaluated) {
        DebugMsg("CAnimObject::Draw(): animation for 0x%08x has not been updated.\n                     Skipping draw that would result in a frame of still pose.\n\n", this);
        return;
    }
    CMatrix *saved = context.modelView;
    context.modelView = &transform;
    void (*execute)(CDrawContext &, void **) = DrawMesh;
    DrawCommand command;
    EAGL::Model *model = mesh->model;
    command.sortKey = (int)model;
    command.secondKey = (unsigned int)this;
    command.execute = execute;
    command.parameters[0] = this;
    command.parameters[1] = mesh;
    command.parameters[2] = (void *)1;
    context.AddCommand((ERenderBins)5, command);
    int flag = mesh->noSortedPass;
    if (!flag) {
        // The original passes the address of the context's pointer, not the matrix it points to.
        const MATRIX4 *viewMatrix = (const MATRIX4 *)&context.modelView;
        COORD3 center;
        center.x = model->boundCenter.x;
        center.y = model->boundCenter.y;
        center.z = model->boundCenter.z;
        float radius = model->boundRadius;
        CMatrix m = JointMatrices()[1];
        PostMultiply(m, transform);
        CVector3 origin(0.0f, 0.0f, 0.0f);
        CVector3 t;
        ::Transform(t, m, origin);
        center.x = t.x;
        center.y = t.y;
        center.z = t.z;
        float depth;
        ClipSphere(*viewMatrix, center, context.camera->nearClip, radius, depth);
        context.modelView = &transform;
        depth *= depth;
        const float limit = 1000000.0f;
        if (!(depth <= limit))
            depth = limit;
        depth *= 256.0f;
        DrawCommand command2;
        command2.sortKey = (int)depth;
        command2.secondKey = (unsigned int)model;
        command2.execute = execute;
        command2.unknown_08 = (unsigned int)this;
        command2.parameters[0] = this;
        command2.parameters[1] = mesh;
        command2.parameters[2] = (void *)flag;
        context.AddCommand((ERenderBins)9, command2);
    }
    context.modelView = saved;
}

void CAnimObject::DrawMesh(CDrawContext &context, void **parameters) {
    CAnimObject *self = (CAnimObject *)parameters[0];
    EALA::Character::Mesh *mesh = (EALA::Character::Mesh *)parameters[1];
    bool sorted = parameters[2] != 0;
    if (self) {
        self->skeleton.PrepForSkinning();
        if (mesh) {
            BPDLightVolume *volume = self->GetLightVolume();
            CLight::SetLightBlock(volume, &context, self->FadeValue());
            mesh->Draw(context, sorted);
        }
    }
}

void CAnimObject::SetLocalBoundingVolume(ISceneNode::EVolumeType type, IVolume *volume) {
    switch (type) {
    case 3:
        localVolumeType3 = volume;
        break;
    case 0:
        localVolumeType0 = volume;
        break;
    case 1:
    case 2:
        break;
    }
}

void CAnimObject::SetWorldBoundingVolume(ISceneNode::EVolumeType type, IVolume *volume) {
    switch (type) {
    case 3:
        worldVolumeType3 = volume;
        break;
    case 0:
        worldVolumeType0 = volume;
        break;
    case 1:
    case 2:
        break;
    }
}

IVolume *CAnimObject::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return localVolumeType3;
    case 0:
    case 1:
    case 2:
        return localVolumeType0;
    case 4:
        return 0;
    }
    return 0;
}

IVolume *CAnimObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
    switch (type) {
    case 3:
        return worldVolumeType3;
    case 0:
    case 1:
    case 2:
        return worldVolumeType0;
    case 4:
        return 0;
    }
    return 0;
}

void CAnimObject::TriggerScriptEvent(int event, void *data, bool immediate) {
    if (script)
        BSObjectTriggerEvent(script, event, data, 0, immediate);
}

void CAnimObject::HandleBulletCollision(CBullet *bullet, const CCollision &collision) {
    CProjectileBullet *projectile = bullet->AsProjectile();
    CThrownBullet *thrown = bullet->AsThrown();
    if (projectile) {
        BS_STRUCT_HitByBulletInfo_struct *info = (BS_STRUCT_HitByBulletInfo_struct *)BSEventGetEventMemoryBlock(32);
        info->bulletType = bullet->GetScriptBulletType();
        info->damage = bullet->GetDamage();
        ISceneNode *firer = bullet->GetFiredBy();
        if (firer)
            info->source = firer->GetScriptObject();
        else
            info->source = (BSObject *)firer;
        CVector3 direction, forward, right;
        const CVector3 &d = direction;
        bullet->GetForward(direction);
        GetForward(forward);
        GetRightward(right);
        float front = Dot(forward, d);
        float side = Dot(right, d);
        if (!(side >= -0.7071f))
            info->direction = 3;
        else if (!(side <= 0.7071f))
            info->direction = 2;
        else if (!(front >= 0.0f))
            info->direction = 0;
        else
            info->direction = 1;
        const SClsnContact *contact = collision.contacts;
        info->location = contact->feature;
        switch (info->location) {
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 13:
        case 14:
        case 15:
        case 16:
        case 17:
        case 18:
        case 19:
        case 20:
            info->damage *= 0.5f;
            break;
        case 0:
        case 1:
            info->damage *= 4.0f;
            break;
        case 2:
        case 9:
        case 10:
        case 11:
        case 12:
            break;
        }
        BSObjectTriggerEvent(script, 40, info, 0, 0);
        if (firer->AsPlayerObject() && !(firer->AsPlayerObject()->pathFlags & 0x8000)) {
            g_GameSettings.Set_hits(1, 0);
            switch (info->location) {
            case 3:
            case 4:
            case 5:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)1, 0);
                break;
            case 6:
            case 7:
            case 8:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)2, 0);
                break;
            case 13:
            case 14:
            case 15:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)4, 0);
                break;
            case 16:
            case 17:
            case 18:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)5, 0);
                break;
            case 19:
            case 20:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)6, 0);
                break;
            case 0:
            case 1:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)0, 0);
                break;
            case 2:
            case 9:
            case 10:
            case 11:
            case 12:
                g_GameSettings.Set_shotLocation(1, (EShotLocations)3, 0);
                break;
            }
        }
        PlayImpactSound(41, 1, contact->position, 0);
    } else if (thrown) {
        thrown->Explode();
    }
}

void CAnimObject::DetectGround() {
    hurtlingBlocked = 0;
    if (groundCheck && gravity && !onGround) {
        CCollision collision;
        CWorldObject *world = g_scene.world;
        IVolume *volume = world->GetWorldBoundingVolume((ISceneNode::EVolumeType)0);
        CVector3 pos = transform.GetPos();
        CLine3 line(CVector3(pos.x, pos.y, pos.z + 100.0f),
                    CVector3(pos.x, pos.y, pos.z - 100.0f));
        CVolFiber fiber(line);
        if (volume->TestCollision(fiber, collision, true) == 1)
            hurtlingBlocked = 1;
    }
    if (hurtlingBlocked) {
        CVector3 &v = velocity;
        v.z = v.y = v.x = 0.0f;
    }
}

void CAnimObject::BeginUpdate(float dt) {
    animRemaining = dt;
    animRate = 1.0f / dt;
    lightVolumes.Update(dt);
    previousPosition = transform.GetPos();
    yawCopy = yaw;
    // The root joint's matrix is the second entry.
    CMatrix root = JointMatrices()[1];
    committedRotation.SetFromMatrix(root);
    committedOffset = CVector3(root.row[3].x, root.row[3].y, root.row[3].z);
    UpdateAnimation(dt);
    if (attached || hurtlingBlocked) {
        velocity.Zero();
    } else if (onGround) {
        if (gravity)
            velocity.z = 0.0f;
    } else if (gravity) {
        float z = velocity.z + dt * -0.002727675484493375f;
        velocity.z = z;
        if (!(__builtin_fabsf(z) <= 0.5f)) {
            if (!(z <= 0.0f))
                velocity.z = 0.5f;
            else
                velocity.z = -0.5f;
        }
        fallStarted = 1;
    }
}

void CAnimObject::AttemptUpdate(float dt) {
    CVector3 move;
    SetScaled(move, velocity, dt);
    float turn = yawRate * dt;
    CMatrix bone = JointMatrices()[1];
    animStep = dt;
    float t = dt * animRate;
    if (!(t <= 1.0f))
        t = 1.0f;
    else if (!(t >= 0.0f))
        t = 0.0f;
    CQuaternion rotation;
    rotation.SetFromMatrix(bone);
    CVector3 position = bone.GetPos();
    SetLerp(pendingOffset, committedOffset, position, t);
    pendingRotation.Slerp(rotation, committedRotation, t);
    pendingRotation.GetMatrix(bone);
    bone.SetPos(pendingOffset);
    if (!(transform.row[3].z >= -250.0f))
        BSObjectTriggerEvent(script, 42, 0, 0, false);
    if (!attached) {
        float angle = yawCopy + turn;
        float low = -3.1415927f;
        float high = 3.1415927f;
        if (!(angle <= high)) {
            do {
                angle -= 6.2831855f;
            } while (angle > high);
        }
        if (!(angle >= low)) {
            do {
                angle += 6.2831855f;
            } while (angle < low);
        }
        yaw = angle;
        transform.BuildRotZ(angle);
        ScaleRows(transform, scale);
        transform.SetPos(previousPosition);
        transform.Translate(move);
    } else if (attachedToLocation) {
        if (!(attachBlend <= 0.0f)) {
            float k = 1.0f / attachBlend;
            CVector3 delta;
            CVector3 from = transform.GetPos();
            CVector3 to = attachLocation.GetPos();
            delta.x = (to.x - from.x) * k;
            delta.y = (to.y - from.y) * k;
            delta.z = (to.z - from.z) * k;
            from.x += delta.x;
            from.y += delta.y;
            from.z += delta.z;
            transform = attachLocation;
            transform.SetPos(from);
            attachBlend -= dt;
        } else {
            transform = attachLocation;
        }
    }
    if (localVolumeType0) {
        PostMultiply(bone, transform);
        if (animatedVolume) {
            CVector3 origin(0.0f, 0.0f, 0.0f);
            ((CVolSphere *)animatedVolume)->center = origin;
        }
        worldVolumeType0->TransformedCopy(*localVolumeType0, bone);
        CVector3 minimum, maximum;
        worldVolumeType0->GetExtents(minimum, maximum);
        extentMinX->value = minimum.x;
        extentMinY->value = minimum.y;
        extentMaxX->value = maximum.x;
        extentMaxY->value = maximum.y;
    } else {
        CVector3 location;
        GetPosition(location);
        extentMinX->value = location.x;
        extentMinY->value = location.y;
        extentMaxX->value = location.x;
        extentMaxY->value = location.y;
    }
    onGround = 0;
}

void CAnimObject::CommitUpdate() {
    animRemaining -= animStep;
    if (!(animRemaining <= 0.0001f))
        animRate = 1.0f / animRemaining;
    DetectGround();
    if (hurtlingBlocked) {
        transform.SetPos(previousPosition);
        DetectGround();
    }
    previousPosition = transform.GetPos();
    yawCopy = yaw;
    committedOffset = pendingOffset;
    committedRotation = pendingRotation;
}

void CAnimObject::OnCollision(const CCollision &) {}

void CAnimObject::Halt() {
    velocity.Zero();
    yawRate = 0.0f;
}

void CAnimObject::ApplyForceTo(const CVector3 &force, float strength) {
    if (attached || hurtlingBlocked)
        return;
    strength *= 0.001953125f;
    velocity = force;
    float length = sqrtf(velocity.LengthSquared());
    if (length != 0.0f)
        velocity *= 1.0f / length;
    velocity *= strength;
    BeginHurtling();
}

void CAnimObject::BeginHurtling() {
    if (!attached && !hurtlingBlocked) {
        hurtling = 1;
        onGround = 0;
    }
}

void CAnimObject::GetTMLocalToWorld(EAGL::Transform &out) const { out = *(const EAGL::Transform *)&transform; }
void CAnimObject::GetTMLocalToWorld(CMatrix &out) const { out = transform; }

int CAnimObject::IsVisible(CDrawContext &context) const {
    if (alwaysVisible)
        return 1;
    if (localVolumeType3)
        worldVolumeType3->TransformedCopy(*localVolumeType3, transform);
    if (worldVolumeType3)
        return worldVolumeType3->TestVisibility(context);
    EAGL::Model *model = mesh->model;
    COORD3 center;
    GetSphereCenter(center, *model);
    float radius = model->boundRadius;
    CVector3 world(center.x, center.y, center.z);
    ::Transform(world, transform, world);
    return context.IsSphereInView(world, radius);
}

unsigned int CAnimObject::IsDrawEnabled() const { return 1; }
EClsnId CAnimObject::GetCollisionId() const { return collisionId; }

void CAnimObject::Reset() {
    transform.Ident();
    onGround = 0;
    yaw = 0.0f;
}

void CAnimObject::SetPosition(const CVector3 &position) { transform.SetPos(position); }
void CAnimObject::Move(const CVector3 &offset) { transform.Translate(offset); }

void CAnimObject::Yaw(float angle) {
    RotateYaw(transform, angle);
    float heading = yaw + angle;
    float lower = -3.1415927f;
    float upper = 3.1415927f;
    if (!(heading <= upper)) {
        do {
            heading -= 6.2831855f;
        } while (heading > upper);
    }
    if (!(heading >= lower)) {
        do {
            heading += 6.2831855f;
        } while (heading < lower);
    }
    yaw = heading;
}

float CAnimObject::GetYaw() const { return yaw; }

void CAnimObject::SetYaw(float angle) {
    float negativePi = -3.14159274f, pi = 3.14159274f;
    if (!(angle <= pi)) {
        do {
            angle -= 6.28318548f;
        } while (angle > pi);
    }
    if (!(angle >= negativePi)) {
        do {
            angle += 6.28318548f;
        } while (angle < negativePi);
    }
    yaw = angle;
    yawCopy = angle;
}

void CAnimObject::Orthonormalize() { transform.Orthonormalize(); }
void CAnimObject::GetPosition(CVector3 &out) const { out = transform.GetPos(); }
void CAnimObject::GetRightward(CVector3 &out) const { out = transform.GetRight(); }
void CAnimObject::GetForward(CVector3 &out) const { out = transform.GetFront(); }
void CAnimObject::GetUpward(CVector3 &out) const { out = transform.GetUp(); }
void CAnimObject::EnterLightVolume(BPDLightVolume *volume) { lightVolumes.AddVolume(volume); }
void CAnimObject::ExitLightVolume(BPDLightVolume *volume) { lightVolumes.RemoveVolume(volume); }
BPDLightVolume *CAnimObject::GetLightVolume() { return lightVolumes.GetVolume(); }
void CAnimObject::SetTMLocalToWorld(const CMatrix &matrix) { transform = matrix; }

void CAnimObject::AttachToLocation(const CMatrix &location, float blend) {
    attached = 1;
    attachedToLocation = 1;
    attachBlend = blend;
    attachLocation = location;
}

void CAnimObject::SetAttached(bool value) {
    attached = value;
    attachedToLocation = 0;
    attachBlend = -1.0f;
}

COORD3 CAnimObject::GetPosition() {
    COORD3 position;
    GetPosition(*(CVector3 *)&position);
    return position;
}

float CAnimObject::GetRotation() { return GetYaw(); }

void CAnimObject::SetPosition(const COORD3 &position) {
    SetPosition(*(const CVector3 *)&position);
}

void CAnimObject::SetRotation(const float &angle) { SetYaw(angle); }

void CAnimObject::MarkForDestruction(int flag) {
    ISubject::MarkForDestruction(flag);
    g_scene.Remove(*this);
}

void CAnimObject::Destroy() { g_AnimObjFactory.ReleaseObject(this); }

int CAnimObject::AO_OpcodeHandler::Execute(EALA::Character::Opcode &opcode) {
    int result = 1;
    int param = (opcode.field_06 << 16) + opcode.argument;
    unsigned short duration = *(unsigned short *)opcode.unknown_08;
    unsigned short id = opcode.kind;
    switch (id) {
    case 0xc804:
        owner->TriggerScriptEvent(126, 0, false);
        break;
    case 0xc805:
        owner->TriggerScriptEvent(128, 0, false);
        break;
    case 0xc807:
        owner->TriggerScriptEvent(130, 0, false);
        break;
    case 0xc808:
        owner->TriggerScriptEvent(219, 0, false);
        break;
    case 0xc809:
        owner->TriggerScriptEvent(220, 0, false);
        break;
    case 0xc80a:
        owner->TriggerScriptEvent(169, 0, false);
        break;
    case 0xc810:
        owner->TriggerScriptEvent(238, 0, false);
        break;
    case 0xc80c:
        owner->TriggerScriptEvent(180, 0, false);
        break;
    case 0xca1e:
        if (param == 3)
            owner->TriggerScriptEvent(250, 0, false);
        PlayEnemyMovement(0xca1e, param, owner);
        break;
    case 0xca00: case 0xca0a: case 0xca13: case 0xca16: case 0xca18: case 0xca19:
    case 0xca22: case 0xca24: case 0xca29: case 0xca2f: case 0xca34: case 0xca38:
    case 0xca39: case 0xca3b: case 0xca3d: case 0xca43: case 0xca53: case 0xca5a:
    case 0xca5d:
        PlayEnemyMovement(id, param, owner);
        break;
    case 0xcaf0:
        PlayAnimTriggeredSound(param, owner);
        break;
    case 0xc806:
        owner->TriggerScriptEvent(129, (void *)param, false);
        PlayReloadSound(param, owner);
        break;
    case 0xc803:
        owner->TriggerScriptEvent(127, (void *)param, false);
        break;
    case 0xc80d:
        owner->AsSoldierObject()->SetHeadTrackPlayer(true);
        break;
    case 0xc80e:
        owner->AsSoldierObject()->SetHeadTrackPlayer(false);
        break;
    case 0xc811:
        owner->TriggerScriptEvent(240, (void *)(unsigned short)param, false);
        break;
    case 0xc80b: {
        unsigned short motor = param;
        int port = 0;
        CPlayerWeaponObject *weapon = owner->AsPlayerWeaponObject();
        // The binary tests these flags, but both paths do the same thing; the form is inferred.
        if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
            if (weapon)
                port = weapon->player->GetPlayerIndex();
        } else {
            if (weapon)
                port = weapon->player->GetPlayerIndex();
        }
        if (!duration)
            duration = 1;
        g_inputMgr.SetFeedback(port, motor, 0, 1.0f, (float)(unsigned int)duration * 0.1f);
        break;
    }
    case 0xca80:
        owner->TriggerScriptEvent(param + 356, (void *)param, false);
        break;
    case 0xca81:
        owner->TriggerScriptEvent(138, (void *)(param == 0), false);
        break;
    case 0xca82:
        owner->TriggerScriptEvent(131, 0, false);
        break;
    case 0xcb00:
        owner->stateDone = 1;
        break;
    case 0xcb01:
        owner->stateDone = 0;
        break;
    case 0xcb02:
        owner->OnSwordDraw();
        break;
    case 0xcb03:
        owner->OnSwordSheath();
        break;
    case 0xcb04:
        owner->TriggerScriptEvent(472, 0, false);
        break;
    case 0xc80f:
    case 0xc900:
        break;
    default: {
        char message[80];
        result = 0;
        sprintf(message, "Unknown or Unhandled opcode: %04x\n", id);
        break;
    }
    }
    return result;
}

CAnimObject::StateDone::StateDone() : event(-1), owner(0) {}

void CAnimObject::StateDone::Execute() {
    if (owner)
        owner->stateDone = 1;
    if (event >= 0)
        BSObjectTriggerEvent(owner->GetScriptObject(), event, 0, 0, true);
}

void CAnimObject::StartAnimAdjust(const CVector3 &target, float value, bool blend) {
    adjustTarget = target;
    adjustValue = value;
    adjustBlend = blend;
    SetAnimCallback((EAnimCallback)2);
}

int CAnimObject::LineAlmostCollided(CBullet *) const {}
