// AI-assisted reconstruction from GR8E69, with Medal of Honor: Frontline as a semantic reference; see
// docs/SceneObjects.md. Original source file: static_obj.cpp. Member names are descriptive.
#include "profile.h"
#include <map>
#include "DwiContainers.h"
#include "GameObjects.h"
#include "SceneObjects.h"
#include "Volume.h"
#include "PlayerObject.h"
#include "Camera.h"
#include "HitByBulletInfo.h"
#include "ObserverTypes.h"
#include "MathFun.h"
#include "DrawContext.h"
#include "StaticMesh.h"
#include "Light.h"
#include "NormColor.h"
#include "ScriptRuntime.h"
#include "TriggerObject.h"
#include "BasisRotation.h"
#include "AIFilterGlobal.h"
#include "AISplinePath.h"
#include "Bullet.h"
#include "BSGameObject.h"
#include "ScriptTimers.h"
#include "GameSettings.h"
#include "StaticObjectFactory.h"

int Gameloop_QueryState();
extern "C" float sqrtf(float);
extern int g_bInMultiplayerMode;
float MathFunAtan2F(float, float);
float MathFunNormalizeAngleNegativePiToPi(float);
void MathFunRotateAboutZ(float *, float *, float);
unsigned int GetFrameCount();
extern int BSObjectTriggerEvent(BSObject *, unsigned short, void *, BSObject *, bool);
extern CAIFilterGlobal g_aigAIFilterGlobalObject;
void *BSEventGetEventMemoryBlock(unsigned int);
void DestroyDumpObject(CStaticObject *);

static inline void InitPathDefaults(CStaticObject &object, float turnSlowdown) {
    object.flags.pathFlag1 = 0;
    object.collisionId = (EClsnId)-1;
    object.pathTurnSlowdown = turnSlowdown;
}

static inline int ReversePlayback(const CStaticObject &o) { return o.flags.playReverse; }

static inline void SetScaled(CVector3 &r, const CVector3 &v, float s) {
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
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

static inline float fabsf(float x) { return __builtin_fabsf(x); }

// Turn about an axis in place, keeping the position.
static inline void RotateInPlace(CMatrix *m, const CVector3 &axis, float angle) {
    CMatrix rotation;
    CMatrix *r = &rotation;
    CVector3 pos = m->GetPos();
    m->SetPos(CVector3(0.0f, 0.0f, 0.0f));
    r->BuildRot(axis, angle);
    CMatrix::s_TempMat = *m;
    m->Multiply(*r, CMatrix::s_TempMat);
    m->SetPos(pos);
}

// The frame layout shows the axis is this inline's own local, placed before RotateInPlace's locals.
static inline void RotateX(CMatrix *m, float angle) {
    CVector3 axis(1.0f, 0.0f, 0.0f);
    RotateInPlace(m, axis, angle);
}

static inline CVector3 ZAxis() { return CVector3(0.0f, 0.0f, 1.0f); }

static inline void Direction(CVector3 &result, const CVector3 &to, const CVector3 &from) {
    result.x = to.x - from.x;
    result.y = to.y - from.y;
    result.z = to.z - from.z;
    float length = sqrtf(result.LengthSquared());
    if (length)
        result *= 1.0f / length;
}

static inline ISceneNode *Other(const CCollision &collision, CStaticObject *self) {
    return (ISceneNode *)(collision.first != self ? collision.first : collision.second);
}

static inline float Dot(const CVector3 &a, const CVector3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

static inline bool HasFlag(unsigned int flags, unsigned int mask) { return (flags & mask) != 0; }

static inline int ThrownType(const CThrownBullet *thrown) { return thrown->type; }

static inline void SetSum(CVector3 &r, const CVector3 &a, const CVector3 &b) {
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
}

static inline int Mission() { return g_GameSettings.profile->saveData.mission; }

static inline int Level() { return g_GameSettings.profile->saveData.level; }

CStaticObject::CStaticObject()
    : nextFree(0), previousStatic(0), nextStatic(0), model(0), pathSpeed(0.0f), pathMaxSpeed(0.0f),
      pathAcceleration(0.0f), pathFollowTarget(0), pathFollowDistanceSquared(0.0f), pathState(0),
      script(0), motionEvent(-1), motionFrame(0),
      motionEnd(0), motionFrameCount(0), motionSpeed(0), motionStart(0), dumpAge(0.0f), motionSpeedKey(0) {
    transform.Ident();
    field_90 = 1.997999787f;
    flags.scriptMoving = 0;
    flags.scriptRotating = 0;
    flags.allowCollisionDamage = 0;
    InitPathDefaults(*this, 0.5f);
    worldVolumeType3 = 0;
    worldVolumeType0 = 0;
    localVolumeType3 = 0;
    localVolumeType0 = 0;
    scriptMoveTime = scriptRotateTime = 0.0f;
    pathState = 0;
    velocity.Zero();
    flags.dumpObject = 0;
    flags.attached = 0;
    mechFlags = 0;
    destructionTimer = 3.402823466e+38f;
    flags.motionPlaying = 0;
    flags.motionRelative = 0;
}

CStaticObject::~CStaticObject() {
    Gameloop_QueryState();
}

void CStaticObject::InitMotionProperties(CStaticMesh *mesh, int frameCount, int speed, int loop, int rate, int enabled, MotionFrame *frames) {
    model = mesh;
    motionFrameCount = frameCount;
    motionSpeed = speed;
    motionLoop = loop;
    motionRate = rate;
    flags.hasMotion = enabled != 0;
    motionKey = 0;
    motionFrames = frames;
    motionTimer = 0;
}

void CStaticObject::SetLocalBoundingVolume(ISceneNode::EVolumeType type, IVolume *volume) {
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

void CStaticObject::SetWorldBoundingVolume(ISceneNode::EVolumeType type, IVolume *volume) {
    switch (type) {
    case 3:
        if (volume != worldVolumeType0)
            volume->TransformedCopy(*volume, transform);
        worldVolumeType3 = volume;
        break;
    case 0:
        if (volume != worldVolumeType3)
            volume->TransformedCopy(*volume, transform);
        worldVolumeType0 = volume;
        if (GetCollisionId() == (EClsnId)-1)
            SetCollisionId((EClsnId)0);
        break;
    case 1:
    case 2:
        break;
    }
}

IVolume *CStaticObject::GetLocalBoundingVolume(ISceneNode::EVolumeType type) const {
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

IVolume *CStaticObject::GetWorldBoundingVolume(ISceneNode::EVolumeType type) const {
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

void CStaticObject::Init() {
    orientation.SetFromMatrix(transform);
    flags.scriptRotating = 0;
    flags.scriptMoving = 0;
    flags.drawEnabled = 1;
    flags.scriptScaling = 0;
    scriptScaleBase = 1.0f;
    velocity.Zero();
    pathState = 0;
    pathTurnSlowdown = 0.5f;
    flags.allowCollisionDamage = 0;
    flags.pathFlag1 = 0;
    maxLightPriority = -1;
}

// PlayAnimation seeds motionStart. AnimUpdate advances this word at +0x24c.
void CStaticObject::AnimUpdate(float dt) {
    if (motionFrameCount && motionSpeed) {
        motionElapsed += dt;
        if (!(motionElapsed < (float)motionSpeed)) {
            float interval;
            do {
                interval = motionSpeed;
                motionElapsed -= interval;
                if (flags.playReverse)
                    motionStart--;
                else
                    motionStart++;
            } while (motionElapsed >= interval);
        }
        if (motionEnd) {
            if (motionStart >= motionEnd && ReversePlayback(*this) == 0) {
                if (motionEvent != -1) {
                    TriggerScriptEvent(motionEvent, 0, false);
                    motionEvent = -1;
                }
                motionStart = motionEnd - 1;
                motionSpeed = 0;
            } else if (motionStart <= motionEnd && flags.playReverse) {
                if (motionEvent != -1) {
                    TriggerScriptEvent(motionEvent, 0, false);
                    motionEvent = -1;
                }
                motionStart = motionEnd;
                motionSpeed = 0;
            }
        } else if (flags.playReverse) {
            while (motionStart < 0)
                motionStart += motionFrameCount;
        } else {
            while (motionStart >= motionFrameCount)
                motionStart -= motionFrameCount;
        }
    }
}

void CStaticObject::BeginScriptMotionUpdate(float) {
    pathPosition = transform.GetPos();
    if (flags.scriptMoving && !(scriptMoveTime > 0.0f)) {
        TriggerScriptEvent((unsigned short)scriptMoveEvent, 0, 0);
        scriptMoveTime = 0.0f;
        flags.scriptMoving = 0;
        velocity.Zero();
    }
    if (flags.scriptRotating) {
        orientation.Normalize();
        if (!(scriptRotateTime > 0.0f)) {
            TriggerScriptEvent((unsigned short)scriptRotateEvent, 0, 0);
            scriptRotateTime = 0.0f;
            flags.scriptRotating = 0;
            scriptRotationDelta.Set(0.0f, 0.0f, 0.0f, 1.0f);
        }
    }
    if (flags.scriptScaling && !(scriptScaleRate > 0.0f)) {
        TriggerScriptEvent((unsigned short)scriptScaleEvent, 0, 0);
        scriptScaleRate = 0.0f;
        scriptScaleTarget = 0.0f;
        flags.scriptScaling = 0;
    }
}

void CStaticObject::BeginAnimMotionUpdate(float dt) {
    if (motionLoop != 0 && motionRate != 0.0f) {
        animPosition = transform.GetPos();
        animOrientation.SetFromMatrix(transform);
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
                dumpAge = 0.0f;
                if (motionPlayEvent != -1) {
                    TriggerScriptEvent((unsigned short)motionPlayEvent, 0, 0);
                    motionPlayEvent = -1;
                }
                flags.motionPlaying = 0;
                motionTimer = motionKey - 1;
            }
        } else {
            motionTimer %= motionLoop;
            next %= motionLoop;
        }
        CVector3 from = KeyPosition(motionFrames, motionTimer);
        CVector3 to = KeyPosition(motionFrames, next);
        if (motionSpeedKey != motionTimer) {
            CVector3 delta;
            SetSub(delta, to, from);
            dumpAge = sqrtf(delta.LengthSquared()) * (60.0f / motionRate);
            motionSpeedKey = motionTimer;
        }
        float t = motionKeyTime / motionRate;
        if (!(t >= 0.0f))
            t = 0.0f;
        else if (!(t <= 1.0f))
            t = 1.0f;
        CVector3 pos;
        SetLerp(pos, from, to, t);
        CQuaternion current = KeyRotation(motionFrames, motionTimer);
        CQuaternion target = KeyRotation(motionFrames, next);
        CQuaternion rotation;
        rotation.Slerp(target, current, t);
        if (flags.motionRelative) {
            if (!flags.hasMotion) {
                CVector3 player;
                g_scene.GetPlayer(0)->GetPosition(player);
                pos += player;
            }
        }
        if (flags.hasMotion) {
            CVector3 first = motionFrames[0].position;
            pos -= first;
            motionStartOrientation.Rotate(pos, pos);
            pos += motionStartPosition;
            rotation.Multiply(motionStartOrientation);
        }
        SetSub(velocity, pos, animPosition);
        float scale = 1.0f / dt;
        motionResetOrientation = rotation;
        velocity *= scale;
        motionRemaining = dt;
        motionSampleRate = scale;
    }
}

void CStaticObject::BeginUpdate(float dt) {
    float timer = destructionTimer;
    if (timer != 3.4028235e38f) {
        if (!(timer <= 0.0f)) {
            float next = timer - dt;
            destructionTimer = next;
            if (!(next > 0.0f))
                destructionTimer = 0.0f;
        } else if (!(timer < 0.0f)) {
            MarkForDestruction(1);
            return;
        } else {
            float next = timer + 1.0f;
            destructionTimer = next;
            if (!(next < 0.0f))
                destructionTimer = 0.0f;
        }
    }
    lightVolumes.Update(dt);
    fade.Update(dt * 0.0166666675f);
    AnimUpdate(dt);
    if (pathState > 1) {
        BeginPathMotionUpdate(dt);
    } else {
        Flags current = flags;
        if (ScriptMoving() || ScriptRotating() || ScriptScaling()) {
            BeginScriptMotionUpdate(dt);
            flags.attached = 0;
        } else if (current.motionPlaying) {
            BeginAnimMotionUpdate(dt);
        } else {
            if (g_bInMultiplayerMode && current.dumpObject)
                dumpAge += dt * 0.012f;
            IVolume *world = worldVolumeType0;
            if (world) {
                CVector3 min, max;
                world->GetExtents(min, max);
                extentMinX->value = min.x;
                extentMinY->value = min.y;
                extentMaxX->value = max.x;
                extentMaxY->value = max.y;
            } else {
                CVector3 position;
                GetPosition(position);
                extentMinX->value = position.x;
                extentMinY->value = position.y;
                extentMaxX->value = position.x;
                extentMaxY->value = position.y;
            }
        }
    }
    model->Update(dt);
}

void CStaticObject::AttemptScriptMotionUpdate(float dt) {
    float moveStep = dt;
    float turnStep = dt;
    float scale = scriptScaleBase;
    CVector3 delta;
    delta.Zero();
    if (flags.scriptMoving) {
        if (!(dt <= scriptMoveTime))
            moveStep = scriptMoveTime;
        SetScaled(delta, velocity, moveStep);
    }
    if (flags.scriptRotating) {
        if (!(dt <= scriptRotateTime))
            turnStep = scriptRotateTime;
        if (!(turnStep >= 1.0f)) {
            CQuaternion identity;
            CQuaternion &q = identity;
            q.w = 1.0f;
            q.x = 0.0f;
            q.y = 0.0f;
            q.z = 0.0f;
            scriptTargetOrientation.Slerp(scriptRotationDelta, q, turnStep);
        } else {
            scriptTargetOrientation = scriptRotationDelta;
        }
        scriptTargetOrientation.Multiply(orientation);
    } else {
        scriptTargetOrientation = orientation;
    }
    if (flags.scriptScaling) {
        if (!(dt <= scriptScaleRate))
            dt = scriptScaleRate;
        scale += scriptScaleTarget * dt;
    }
    scriptTargetOrientation.GetMatrix(transform);
    transform.SetPos(pathPosition);
    ::Transform(delta, transform, delta);
    transform.SetPos(delta);
    CMatrix scaling;
    scaling.BuildScale(scale);
    CMatrix::s_TempMat = transform;
    transform.Multiply(scaling, CMatrix::s_TempMat);
    scriptMoveStep = moveStep;
    scriptRotateStep = turnStep;
    scriptScaleStep = dt;
    IVolume *world = worldVolumeType0;
    if (world) {
        world->TransformedCopy(*localVolumeType0, transform);
        CVector3 min, max;
        worldVolumeType0->GetExtents(min, max);
        extentMinX->value = min.x;
        extentMinY->value = min.y;
        extentMaxX->value = max.x;
        extentMaxY->value = max.y;
    } else {
        CVector3 position;
        GetPosition(position);
        extentMinX->value = position.x;
        extentMinY->value = position.y;
        extentMaxX->value = position.x;
        extentMaxY->value = position.y;
    }
}

void CStaticObject::AttemptAnimMotionUpdate(float dt) {
    if (motionLoop != 0 && motionRate != 0.0f) {
        CVector3 delta;
        SetScaled(delta, velocity, dt);
        motionStep = dt;
        float t = dt * motionSampleRate;
        if (!(t <= 1.0f))
            t = 1.0f;
        else if (!(t >= 0.0f))
            t = 0.0f;
        CQuaternion rotation;
        rotation.Slerp(motionResetOrientation, animOrientation, t);
        rotation.GetMatrix(transform);
        transform.SetPos(animPosition);
        transform.Translate(delta);
    }
    IVolume *world = worldVolumeType0;
    if (world) {
        world->TransformedCopy(*localVolumeType0, transform);
        CVector3 min, max;
        worldVolumeType0->GetExtents(min, max);
        extentMinX->value = min.x;
        extentMinY->value = min.y;
        extentMaxX->value = max.x;
        extentMaxY->value = max.y;
    } else {
        CVector3 position;
        GetPosition(position);
        extentMinX->value = position.x;
        extentMinY->value = position.y;
        extentMaxX->value = position.x;
        extentMaxY->value = position.y;
    }
}

void CStaticObject::AttemptPathMotionUpdate(float dt) {
    CVector3 dir;
    SetSub(dir, pathDest, pathPosition);
    float length = sqrtf(dir.LengthSquared());
    if (length != 0.0f)
        dir *= 1.0f / length;
    if (!flags.pathFlag1) {
        CVector3 right, v, up;
        v = transform.GetFront();
        float yaw = MathFunAtan2F(v.x, v.y);
        MathFunRotateAboutZ(&v.x, &v.y, -yaw);
        float pitch = MathFunAtan2F(-v.z, v.y);
        v = dir;
        float targetYaw = MathFunAtan2F(v.x, v.y);
        MathFunRotateAboutZ(&v.x, &v.y, -targetYaw);
        float targetPitch = MathFunAtan2F(-v.z, v.y);
        float turn = MathFunNormalizeAngleNegativePiToPi(targetYaw - yaw);
        if (!(turn >= -0.008726647f)) {
            if (!(pathYawRate <= 0.0f)) {
                if (!(fabsf(pathYawRate / pathTurnAcceleration) + 2.0f < fabsf(turn / pathYawRate))) {
                    pathYawRate -= pathTurnAcceleration;
                } else {
                    pathYawRate += pathTurnAcceleration;
                    if (!(pathYawRate <= pathMaxTurnRate))
                        pathYawRate = pathMaxTurnRate;
                }
            } else {
                pathYawRate += pathTurnAcceleration;
                if (!(pathYawRate <= pathMaxTurnRate))
                    pathYawRate = pathMaxTurnRate;
            }
        } else if (!(turn <= 0.008726647f)) {
            if (!(pathYawRate >= 0.0f)) {
                if (!(fabsf(pathYawRate / pathTurnAcceleration) + 2.0f < fabsf(turn / pathYawRate))) {
                    pathYawRate += pathTurnAcceleration;
                } else {
                    pathYawRate -= pathTurnAcceleration;
                    if (!(pathYawRate >= -pathMaxTurnRate))
                        pathYawRate = -pathMaxTurnRate;
                }
            } else {
                pathYawRate -= pathTurnAcceleration;
                if (!(pathYawRate >= -pathMaxTurnRate))
                    pathYawRate = -pathMaxTurnRate;
            }
        } else {
            pathYawRate = pathYawRate * 0.6f;
        }
        turn = MathFunNormalizeAngleNegativePiToPi(targetPitch - pitch);
        if (!(turn >= -0.008726647f)) {
            if (!(pathPitchRate <= 0.0f)) {
                if (!(fabsf(pathPitchRate / pathTurnAcceleration) + 2.0f < fabsf(turn / pathPitchRate))) {
                    pathPitchRate -= pathTurnAcceleration;
                } else {
                    pathPitchRate += pathTurnAcceleration;
                    if (!(pathPitchRate <= pathMaxTurnRate))
                        pathPitchRate = pathMaxTurnRate;
                }
            } else {
                pathPitchRate += pathTurnAcceleration;
                if (!(pathPitchRate <= pathMaxTurnRate))
                    pathPitchRate = pathMaxTurnRate;
            }
        } else if (!(turn <= 0.008726647f)) {
            if (!(pathPitchRate >= 0.0f)) {
                if (!(fabsf(pathPitchRate / pathTurnAcceleration) + 2.0f < fabsf(turn / pathPitchRate))) {
                    pathPitchRate += pathTurnAcceleration;
                } else {
                    pathPitchRate -= pathTurnAcceleration;
                    if (!(pathPitchRate >= -pathMaxTurnRate))
                        pathPitchRate = -pathMaxTurnRate;
                }
            } else {
                pathPitchRate -= pathTurnAcceleration;
                if (!(pathPitchRate >= -pathMaxTurnRate))
                    pathPitchRate = -pathMaxTurnRate;
            }
        } else {
            pathPitchRate = pathPitchRate * 0.6f;
        }
        RotateX(&transform, -pathPitchRate);
        right = transform.GetRight();
        v = transform.GetFront();
        up = transform.GetUp();
        MathFunRotateAboutZ(&right.x, &right.y, -pathYawRate);
        MathFunRotateAboutZ(&v.x, &v.y, -pathYawRate);
        MathFunRotateAboutZ(&up.x, &up.y, -pathYawRate);
        transform.SetRight(right);
        transform.SetFront(v);
        transform.SetUp(up);
        if (GetFrameCount() & 0x20)
            transform.Orthonormalize();
    }
    float speed;
    if (pathTurnSlowdown != 0.0f)
        speed = pathMaxSpeed * (1.0f - pathTurnSlowdown / pathMaxTurnRate * fabsf(pathYawRate));
    else
        speed = pathMaxSpeed;
    speed = MathFunRandomReal(0.8f * speed, speed);
    if (!(pathSpeed <= speed)) {
        pathSpeed = pathPreviousSpeed - 2.0f * pathAcceleration * dt;
        if (!(pathSpeed >= speed))
            pathSpeed = speed;
    } else {
        pathSpeed = pathAcceleration * dt + pathPreviousSpeed;
        if (!(pathSpeed <= speed))
            pathSpeed = speed;
    }
    if (flags.pathFlag1) {
        dir *= pathSpeed * dt;
    } else {
        float step = pathSpeed * dt;
        CVector3 front = transform.GetFront();
        SetScaled(dir, front, step);
    }
    dir += pathPosition;
    transform.SetPos(dir);
    IVolume *world = worldVolumeType0;
    if (world) {
        CVector3 min, max;
        world->TransformedCopy(*localVolumeType0, transform);
        worldVolumeType0->GetExtents(min, max);
        extentMinX->value = min.x;
        extentMinY->value = min.y;
        extentMaxX->value = max.x;
        extentMaxY->value = max.y;
    } else {
        CVector3 position;
        GetPosition(position);
        extentMinX->value = position.x;
        extentMinY->value = position.y;
        extentMaxX->value = position.x;
        extentMaxY->value = position.y;
    }
}

void CStaticObject::AttemptUpdate(float dt) {
    if (pathState > 1) {
        AttemptPathMotionUpdate(dt);
    } else if (ScriptMoving() || ScriptRotating() || ScriptScaling()) {
        if (!flags.attached)
            AttemptScriptMotionUpdate(dt);
    } else if (flags.motionPlaying) {
        AttemptAnimMotionUpdate(dt);
    }
}
void CStaticObject::CommitScriptMotionUpdate() {
    pathPosition = transform.GetPos();
    if (flags.scriptMoving) {
        float time = scriptMoveTime -= scriptMoveStep;
        if (!(time >= 0.0f))
            time = 0.0f;
        scriptMoveTime = time;
    }
    if (flags.scriptRotating) {
        orientation = scriptTargetOrientation;
        float time = scriptRotateTime -= scriptRotateStep;
        if (!(time >= 0.0f))
            time = 0.0f;
        scriptRotateTime = time;
    }
    if (flags.scriptScaling) {
        scriptScaleBase += scriptScaleStep * scriptScaleTarget;
        float time = scriptScaleRate -= scriptScaleStep;
        if (!(time >= 0.0f))
            time = 0.0f;
        scriptScaleRate = time;
    }
}

void CStaticObject::CommitAnimMotionUpdate() {
    if (motionLoop != 0 && motionRate != 0.0f) {
        motionRemaining -= motionStep;
        if (!(motionRemaining <= 0.0001f))
            motionSampleRate = 1.0f / motionRemaining;
        animPosition = transform.GetPos();
        animOrientation.SetFromMatrix(transform);
    }
}

void CStaticObject::CommitPathMotionUpdate() {
    pathPosition = transform.GetPos();
    pathPreviousSpeed = pathSpeed;
    UpdatePathMotionDestAndSpeed();
}

void CStaticObject::CommitUpdate() {
    IVolume *world = worldVolumeType3;
    if (world != worldVolumeType0)
        world->TransformedCopy(*localVolumeType0, transform);
    if (pathState > 1) {
        CommitPathMotionUpdate();
    } else if (ScriptMoving() || ScriptRotating() || ScriptScaling()) {
        CommitScriptMotionUpdate();
    } else if (flags.motionPlaying) {
        CommitAnimMotionUpdate();
    }
    WeakPtr<CLight, 8> &light = attachedLight;
    if (light) {
        CMatrix matrix;
        CMatrix *saved = &matrix;
        GetTMLocalToWorld(*saved);
        saved->PreTranslate(attachedLightOffset);
        ((IMovingSceneNode *)light.GetSubject())->SetTMLocalToWorld(*saved);
    }
}

void CStaticObject::Draw(CDrawContext &context) {
    CStaticMesh *mesh = model;
    mesh->SetFrame(motionStart);
    model->RebindAnimatedTextures();
    CMatrix *saved = context.modelView;
    if (g_bInMultiplayerMode && flags.dumpObject) {
        float angle = dumpAge;
        float low = -3.1415927410125732f, high = 3.1415927410125732f;
        if (!(angle <= high)) {
            do {
                angle -= 6.2831854820251465f;
            } while (angle > high);
        }
        if (!(angle >= low)) {
            do {
                angle += 6.2831854820251465f;
            } while (angle < low);
        }
        dumpAge = angle;
        CVector3 position = transform.GetPos();
        CVector3 scale(2.0f, 2.0f, 2.0f);
        transform.BuildScale(scale);
        const CVector3 &axis = ZAxis();
        RotateInPlace(&transform, axis, -dumpAge);
        transform.SetPos(position);
    }
    context.modelView = &transform;
    if (model->mesh->part0) {
        DrawCommand command;
        command.parameters[0] = this;
        command.execute = ExecuteDraw;
        command.parameters[1] = model->mesh->part0;
        command.parameters[2] = (void *)0;
        context.AddCommand((ERenderBins)4, command);
    }
    if (model->mesh->part1) {
        DrawCommand command;
        CVector3 position;
        GetPosition(position);
        position -= context.camera->localToWorld.GetPos();
        command.execute = ExecuteDraw;
        command.sortKey = (int)position.LengthSquared();
        command.parameters[0] = this;
        command.parameters[1] = model->mesh->part1;
        command.parameters[2] = (void *)1;
        context.AddCommand((ERenderBins)9, command);
    }
    DrawDebugInfo(context);
    model->SetFrame(0);
    context.modelView = saved;
}

void CStaticObject::ExecuteDraw(CDrawContext &context, void **parameters) {
    CStaticObject *self = (CStaticObject *)parameters[0];
    int mode;
    if (self->model->IsLightingEnabled() || self->fade.AreFading())
        mode = 4;
    else
        mode = 3;
    void *meshParameters[4];
    meshParameters[0] = self->model;
    meshParameters[1] = (void *)mode;
    meshParameters[2] = (void *)context.drawArgument;
    meshParameters[3] = parameters[2];
    CNormColor color;
    color.a = 1.0f;
    color.g = color.b = color.r = 1.0f;
    color.a = self->FadeValue();
    GlobalColorModifier::SetScale(color);
    CLight::SetLightBlock(self->lightVolumes.GetVolume(), &context, 1.0f);
    CStaticMesh::DrawMesh(context, meshParameters);
    color.a = 1.0f;
    GlobalColorModifier::SetScale(color);
}

void CStaticObject::DrawDebugInfo(CDrawContext &) {}

void CStaticObject::OnCollision(const CCollision &collision) {
    const float wallLimit = 0.642f;
    AttemptCollisionDamage(collision);
    if (pathState > 1) {
        scriptMoveStep = 0.0f;
        scriptRotateStep = 0.0f;
        scriptScaleStep = 0.0f;
        scriptTargetOrientation = orientation;
        if (!Other(collision, this)->AsBullet()) {
            transform.SetPos(pathPosition);
            pathSpeed = pathPreviousSpeed = 0.0f;
        }
    } else if (ScriptMoving() || ScriptRotating() || ScriptScaling()) {
        CPlayerObject *player = Other(collision, this)->AsPlayerObject();
        int stop = 1;
        if (player && collision.contacts && !ScriptScaling()) {
            CMatrix tmp;
            CMatrix &matrix = tmp;
            CVector3 previous, contact;
            contact = collision.contacts->position;
            matrix.FastInverse(transform);
            ::Transform(previous, matrix, contact);
            orientation.GetMatrix(matrix);
            matrix.SetPos(pathPosition);
            ::Transform(previous, matrix, previous);
            CVector3 position, fromPlayer, fromPrevious;
            player->GetPosition(position);
            Direction(fromPlayer, contact, position);
            Direction(fromPrevious, contact, previous);
            float dot = fromPlayer.x * fromPrevious.x;
            dot += fromPlayer.y * fromPrevious.y;
            dot += fromPlayer.z * fromPrevious.z;
            if (!(dot <= 0.0f))
                stop = 0;
        }
        if (stop) {
            flags.attached = 1;
            scriptMoveStep = 0.0f;
            scriptRotateStep = 0.0f;
            scriptScaleStep = 0.0f;
            scriptTargetOrientation = orientation;
            orientation.GetMatrix(transform);
            transform.SetPos(pathPosition);
            CMatrix scaleMatrix;
            CMatrix &scale = scaleMatrix;
            scale.BuildScale(scriptScaleBase);
            CMatrix::s_TempMat = transform;
            transform.Multiply(scale, CMatrix::s_TempMat);
        }
    } else if (flags.motionPlaying) {
        scriptMoveStep = 0.0f;
        scriptRotateStep = 0.0f;
        scriptScaleStep = 0.0f;
        scriptTargetOrientation = orientation;
        velocity.Zero();
        motionResetOrientation.SetFromMatrix(transform);
    }
    ISceneNode *other = Other(collision, this);
    if (other->AsStaticObject() || other->AsHierObject() || other->AsWorldObject()) {
        BSObjectTriggerEvent(script, 171, (void *)&collision, 0, true);
        for (SClsnContact *hit = collision.contacts; hit; hit = hit->next) {
            if (!(__builtin_fabsf(hit->normal.z) >= wallLimit))
                BSObjectTriggerEvent(script, 142, (void *)&collision, 0, true);
        }
    }
}

int CStaticObject::IsVisible(CDrawContext &context) const {
    IVolume *volume = worldVolumeType3;
    int visible;
    if (!volume)
        visible = 1;
    else
        visible = volume->TestVisibility(context);
    return visible;
}

EClsnId CStaticObject::GetCollisionId() const { return (EClsnId)collisionId; }

void CStaticObject::GetTMLocalToWorld(CMatrix &out) const { out = transform; }

void CStaticObject::GetPosition(CVector3 &out) const { out = transform.GetPos(); }

void CStaticObject::GetRightward(CVector3 &out) const { out = transform.GetRight(); }

void CStaticObject::GetForward(CVector3 &out) const { out = transform.GetFront(); }

void CStaticObject::GetUpward(CVector3 &out) const { out = transform.GetUp(); }

void CStaticObject::SetTMLocalToWorld(const CMatrix &matrix) {
    transform = matrix;
    orientation.SetFromMatrix(matrix);
}

void CStaticObject::SetPosition(const CVector3 &position) { transform.SetPos(position); }

void CStaticObject::SetBasis(const CVector3 &right, const CVector3 &front, const CVector3 &up) {
    CMatrix *matrix = &transform;
    matrix->SetRight(right);
    matrix->SetFront(front);
    matrix->SetUp(up);
    orientation.SetFromMatrix(*matrix);
}

void CStaticObject::EnterLightVolume(BPDLightVolume *volume) {
    if (maxLightPriority < 0 || volume->priority <= maxLightPriority)
        lightVolumes.AddVolume(volume);
}

void CStaticObject::ExitLightVolume(BPDLightVolume *volume) {
    if (maxLightPriority < 0 || volume->priority <= maxLightPriority)
        lightVolumes.RemoveVolume(volume);
}

BPDLightVolume *CStaticObject::GetLightVolume() { return lightVolumes.GetVolume(); }

float CStaticObject::CalculateMovementTime(const CVector3 &velocity, const CVector3 &distance) {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    if (velocity.x && distance.x)
        x = distance.x / velocity.x;
    if (velocity.y && distance.y)
        y = distance.y / velocity.y;
    if (velocity.z && distance.z)
        z = distance.z / velocity.z;
    float t = ((!(x >= y) && x > 0.0f) || !y) ? x : y;
    return ((!(t >= z) && t > 0.0f) || !z) ? t : z;
}

void CStaticObject::PlayAnimation(int speed, int start, int end, EBSEventEnum event) {
    if (speed < 0) {
        if (start > end) {
            speed = -speed;
            flags.playReverse = 1;
        } else {
            speed = 0;
            flags.playReverse = 0;
        }
    } else {
        flags.playReverse = 0;
    }
    if (start < 0)
        start = 0;
    if (start >= motionFrameCount)
        start = motionFrameCount - 1;
    if (end < 0)
        end = 0;
    if (end >= motionFrameCount)
        end = motionFrameCount;
    motionSpeed = speed;
    motionFrame = start;
    motionStart = start;
    motionEnd = end;
    motionEvent = event;
}

void CStaticObject::StartMotionPlayback(int start, int end, EBSEventEnum event) {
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
        if (script) {
            int relative = 0;
            TriggerObject *trigger = script->nativeObject;
            if (!flags.hasMotion && trigger->GetBool("MotionIsPlayerRelative"))
                relative = 1;
            flags.motionRelative = relative;
        } else {
            flags.motionRelative = 0;
        }
        motionStartOrientation.SetFromMatrix(transform);
        motionStartPosition = transform.GetPos();
        if (!flags.hasMotion) {
            {
                CQuaternion rotation = KeyRotation(motionFrames, motionTimer);
                animOrientation = rotation;
            }
            animPosition = KeyPosition(motionFrames, motionTimer);
            animOrientation.GetMatrix(transform);
            transform.SetPos(animPosition);
        }
        flags.motionPlaying = 1;
    }
}

void CStaticObject::StopMotionPlayback() { flags.motionPlaying = 0; }

void CStaticObject::ResumeMotionPlayback() { flags.motionPlaying = 1; }

void CStaticObject::ModifyMotionData(MotionData *data) {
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
        if (dumpAge != 0.0f && flags.hasMotion) {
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
        motionTimer = 0;
        motionKey = 0;
        motionRate = 0.0f;
        flags.hasMotion = 0;
        motionFrames = 0;
    }
    flags.motionPlaying = 0;
}

void CStaticObject::TranslateFromScript(const CVector3 &rate, const CVector3 &distance, EBSEventEnum event) {
    scriptMoveEvent = event;
    flags.scriptMoving = 1;
    if (distance.x == 0.0f && distance.y == 0.0f && distance.z == 0.0f)
        scriptMoveTime = 3.4028235e38f;
    else
        scriptMoveTime = CalculateMovementTime(rate, distance);
    velocity = rate;
    pathPosition = transform.GetPos();
}

void CStaticObject::RotateFromScript(const CVector3 &velocity, const CVector3 &distance, EBSEventEnum event) {
    CVector3 speed;
    CVector3 &rate = speed;
    CVector3 angle;
    rate = velocity;
    angle = distance;
    flags.scriptRotating = 1;
    speed.x = -speed.x;
    speed.y = -speed.y;
    rate.z = -rate.z;
    angle.x = -angle.x;
    angle.y = -angle.y;
    angle.z = -angle.z;
    scriptRotateEvent = event;
    scriptRotateTime = CalculateMovementTime(rate, angle);
    CMatrix rotation;
    rotation.BuildRotX(speed.x);
    RotateRoll(rotation, speed.y);
    RotateYaw(rotation, rate.z);
    scriptRotationDelta.SetFromMatrix(rotation);
    pathPosition = transform.GetPos();
}

void CStaticObject::ScaleFromScript(float scale, float time, EBSEventEnum event) {
    scriptScaleEvent = event;
    scriptScaleTarget = scale;
    flags.scriptScaling = 1;
    scriptScaleRate = time / scale;
}

void CStaticObject::SetMovementPath(int path, bool reverse, bool follow, float maxSpeed, float acceleration, float f3,
                                    float f4, BSObject *, float followDistance, bool keepSpeed) {
    if (path > 0) {
        CAISplinePath *spline = g_aigAIFilterGlobalObject.GetSplinePath(path, reverse);
        if (spline == pathTraversal.path) {
            if (!pathTraversal.state || !pathState)
                return;
        } else {
            pathTraversal.PrepareForTraversalForward(spline, false, 0);
            if (follow) {
                lookTraversal.PrepareForTraversalForward(spline, false, 0);
                lookTraversal.state = 3;
            }
        }
        if (!keepSpeed)
            pathSpeed = 0.0f;
        pathMaxSpeed = pathField104 = maxSpeed;
        pathAcceleration = acceleration;
        pathPitchRate = pathYawRate = 0.0f;
        pathMaxTurnRate = f3;
        pathTurnAcceleration = f4;
        if (follow) {
            pathState = 3;
            pathFollowTarget = g_scene.GetPlayer(0);
            pathFollowDistanceSquared = followDistance * followDistance;
        } else {
            pathState = 2;
        }
    } else if (path == -1) {
        if (!pathState)
            pathTraversal.state = 0;
        else
            pathState = 6;
    } else if (path == -2) {
        pathSpeed = 0.0f;
        pathState = 0;
        pathTraversal.state = 0;
        pathMaxSpeed = 0.0f;
    } else {
        if (!pathState)
            pathTraversal.state = 0;
        else
            pathState = 5;
    }
}


void CStaticObject::HandleBulletCollision(CBullet *bullet, const CCollision &collision) {
    CProjectileBullet *projectile = bullet->AsProjectile();
    CThrownBullet *thrown = bullet->AsThrown();
    if (projectile) {
        if (script) {
            ISceneNode *firer = bullet->GetFiredBy();
            if (firer == this) {
                bullet->Penetrate(collision);
            } else {
                if (HasFlag(mechFlags, 1))
                    bullet->Penetrate(collision);
                BS_STRUCT_HitByBulletInfo_struct *info = (BS_STRUCT_HitByBulletInfo_struct *)BSEventGetEventMemoryBlock(32);
                info->bulletType = bullet->GetScriptBulletType();
                info->damage = bullet->GetDamage();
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
                CVector3 position;
                GetPosition(position);
                info->offsetX = contact->position.x - position.x;
                info->offsetY = contact->position.y - position.y;
                BSObjectTriggerEvent(script, 40, info, 0, 0);
            }
        }
    } else if (thrown) {
        if (thrown->GetFiredBy() == this) {
            thrown->Penetrate(collision);
        } else {
            if (ThrownType(thrown) == 1 || ThrownType(thrown) == 2) {
                if (!AsHierTankObject())
                    return;
            }
            if (AsHierTankObject()) {
                BSObject *owner = AsHierTankObject()->GetScriptObject();
                if (*(float *)owner->gameObject->GetScriptData() <= 0.0f)
                    return;
            }
            thrown->Explode();
        }
    }
}

void CStaticObject::SetAttachedLight(CLight *light, const CVector3 &offset) {
    WeakPtr<CLight, 8> &ref = attachedLight;
    ref.Assign((ISubject *)light);
    if (ref) {
        attachedLightOffset = offset;
        CMatrix matrix;
        GetTMLocalToWorld(matrix);
        matrix.PreTranslate(attachedLightOffset);
        ((IMovingSceneNode *)ref.GetSubject())->SetTMLocalToWorld(matrix);
    }
}

void CStaticObject::UpdatePathMotionDestAndSpeed() {
    CVector3 here;
    CVector3 target;
    here = pathPosition;
    switch ((int)pathState) {
    case 5:
    case 6:
    default:
        if (!(pathSpeed > 0.0f)) {
            if (pathState == 6)
                pathState = 1;
            else
                pathState = 0;
            pathSpeed = 0.0f;
            pathMaxSpeed = 0.0f;
            flags.scriptMoving = 0;
        }
    case 2:
    case 3:
    {
        CVector3 forward;
        GetForward(forward);
        pathTraversal.GetNextPointForward(here, forward, &target, 0, 0, 0);
        CVector3 final;
        pathTraversal.GetFinalPointForward(&final);
        float distance = here.DistanceSquared(final);
        if (!(distance >= 400.0f)) {
            float stop = pathSpeed / (pathAcceleration + pathAcceleration);
            stop = stop * stop * 0.001f;
            if (pathTraversal.state == 7 || !(distance >= stop * stop)) {
                pathState = 4;
                here.DistanceSquared(target);
                pathTraversal.GetFinalPointForward(&target);
            }
        }
    }
        pathDest = target;
        break;
    case 4: {
        pathTraversal.GetFinalPointForward(&target);
        if (!(here.DistanceSquared(target) >= 4.0f)) {
            TriggerScriptEvent(53, 0, 0);
            pathSpeed = 0.0f;
            pathMaxSpeed = 0.0f;
            pathTraversal.path = 0;
            pathState = 0;
            flags.scriptMoving = 0;
        }
        pathDest = target;
        break;
    }
    }
    switch ((int)pathState) {
    case 2:
        break;
    case 3: {
        CVector3 leader, toLeader, direction;
        pathFollowTarget->GetPosition(leader);
        SetSub(toLeader, leader, here);
        SetSub(direction, target, here);
        float along = direction.x * toLeader.x + direction.y * toLeader.y + direction.z * toLeader.z;
        float length = sqrtf(direction.LengthSquared());
        if (length != 0.0f)
            direction *= 1.0f / length;
        direction *= along;
        SetSum(leader, here, direction);
        float gap = leader.DistanceSquared(here);
        if (!(along <= 0.0f))
            gap = gap + pathFollowDistanceSquared;
        else
            gap = pathFollowDistanceSquared - gap;
        if (Mission() == 4 && Level() == 2) {
            if (!(gap <= 25.0f))
                pathMaxSpeed = pathField104;
            else if (!(gap >= -25.0f))
                pathMaxSpeed = pathField104 * -0.6f;
            else
                pathMaxSpeed = pathField104 * 0.2f;
        } else {
            if (!(gap <= 25.0f))
                pathMaxSpeed = pathField104;
            else if (gap < -25.0f)
                pathMaxSpeed = 0.0f;
            else
                pathMaxSpeed = pathField104 * 0.6f;
        }
        break;
    }
    case 4:
        pathMaxSpeed = 0.0100100115f;
        break;
    case 5:
    case 6:
        pathMaxSpeed = 0.0f;
        break;
    }
}

void CStaticObject::BeginPathMotionUpdate(float) {
    pathPosition = transform.GetPos();
    pathPreviousSpeed = pathSpeed;
    flags.scriptMoving = 1;
    UpdatePathMotionDestAndSpeed();
}

void CStaticObject::AttemptCollisionDamage(const CCollision &collision) {
    if (!flags.allowCollisionDamage || (pathMaxSpeed == 0.0f && pathSpeed == 0.0f && dumpAge == 0.0f))
        return;
    ISceneNode *other = (ISceneNode *)(collision.first == this ? collision.second : collision.first);
    BS_STRUCT_HitByBulletInfo_struct hit;
    hit.source = script;
    hit.damage = 1.0f;
    hit.location = 9;
    hit.direction = 1;
    hit.bulletType = 5;
    if (AsHierTankObject()) {
        hit.damage = 0.0f;
        if (other->GetScriptObject() && other->GetScriptObject()->nativeObject) {
            int team = other->GetScriptObject()->nativeObject->GetInt("Team");
            CAIObject *ai = GetAIObject();
            if (ai && ai->IsValidTargetTeam(team)) {
                if (other->AsPlayerObject())
                    hit.damage = other->AsPlayerObject()->GetHitpoints();
                else
                    hit.damage = 1.0f;
            }
        }
    } else if (other->AsPlayerObject()) {
        if (other->AsPlayerObject()->IsInvincible()) {
            hit.damage = 0.0f;
        } else {
            BSObject *target = other->GetScriptObject();
            if (target && target->gameObject && target->gameObject->GetScriptData())
                hit.damage = *(float *)script->gameObject->GetScriptData();
        }
    }
    if (other->GetScriptObject())
        BSObjectTriggerEvent(other->GetScriptObject(), 193, &hit, 0, true);
}

void CStaticObject::MarkForDestruction(int flag) {
    ISubject::MarkForDestruction(flag);
    g_scene.Remove(*this);
    if (script)
        script->queueIdentity = ~0U;
}

void CStaticObject::Destroy() {
    if (script && script->gameObject)
        script->gameObject->Destroy();
    else if (flags.dumpObject)
        DestroyDumpObject(this);
    else
        CStaticObjectFactory::DeallocateStaticObject(this);
}

void CStaticObject::TriggerScriptEvent(unsigned short event, void *data, bool immediate) {
    BSObjectTriggerEvent(script, event, data, 0, immediate);
}

void CStaticObject::InitAim(bool enabled, float value) {
    aimValue = value;
    flags.aimEnabled = enabled;
}

void CStaticObject::FadeOut(float duration) { fade.StartFadeOut(duration, 0.0f); }
void CStaticObject::FadeIn(float duration) { fade.StartFadeIn(duration, 0.0f); }
float CStaticObject::FadeValue() const { return fade.FadeValue(); }

void CStaticObject::SerializeSaveData() {
    CMatrix matrix = transform;
    CMatrix *saved = &matrix;
    if (g_GameSettings.SerializingOut() && script && script->nativeObject)
        script->nativeObject->GetMatrix(*saved);
    g_GameSettings.SerializeDelta(matrix, transform);
    if (g_GameSettings.SerializingIn()) {
        orientation.SetFromMatrix(transform);
        IVolume *world = worldVolumeType0;
        if (world) {
            world->TransformedCopy(*localVolumeType0, transform);
            CVector3 min, max;
            worldVolumeType0->GetExtents(min, max);
            extentMinX->value = min.x;
            extentMinY->value = min.y;
            extentMaxX->value = max.x;
            extentMaxY->value = max.y;
        } else {
            CVector3 position;
            GetPosition(position);
            extentMinX->value = position.x;
            extentMinY->value = position.y;
            extentMaxX->value = position.x;
            extentMaxY->value = position.y;
        }
    }
}
