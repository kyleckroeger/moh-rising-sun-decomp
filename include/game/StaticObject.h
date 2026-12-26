// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. CStaticObject: a scene node with a mesh, a transform
// and script, animation and path motion. Method names, parameter types and slot order come from the symbols and the
// original table at 0x802e4920; return types and member names are descriptive, or Frontline's where a comment says so.
#ifndef GAME_STATIC_OBJECT_H
#define GAME_STATIC_OBJECT_H
#ifndef GAME_WHOLE_FILE
#pragma interface // A fragment must not emit the class table; whole files follow the first out-of-line virtual.
#endif
#ifdef GAME_WHOLE_FILE
#include "MovingSceneNode.h" // Not the scene and its containers: staticmesh.cpp's string pool does not have theirs.
#else
#include "SceneNode.h"
#endif
#include "CMatrix.h"
#include "CQuaternion.h"
#include "CVector3.h"
#include "AISplinePath.h"
#include "IGameObject.h"
#include "LightVolumeManager.h"
#include "ObjectFade.h"
#include "../game-containers/TargetTypes.h"
struct BSObject;
struct MotionData;
class IVolume;
class CBullet;
class CCollision;
class CLight;
class CStaticMesh;
class CTankObject;
class CThrownObject;
class CWeapon;
// Original enum tag; its members are unknown.
enum EBSEventEnum { BSEventUnknown = 0 };

// Whole files emit their own weak copies; a fragment refers to those of the whole files.
#ifndef GAME_WHOLE_FILE
extern template class WeakPtr<CLight, 8>;
#endif

struct MotionFrame {
    CVector3 position;
    CQuaternion rotation;
};
// The head of a motion file, followed by its frames. Names inferred.
struct MotionData {
    int unknown_0;
    int rate;
    int loop;
    int hasMotion;
    MotionFrame frames[0];
};
MotionData *InitMotionData(const char *);

class CStaticObject : public IMovingSceneNode, public IGameObject {
  public:
    CStaticObject();
    virtual void MarkForDestruction(int);
    virtual ~CStaticObject();
    // The factory reclaims the storage.
    static void *operator new(unsigned int, void *storage) { return storage; }
    static void operator delete(void *) {}
    virtual void Destroy();
    virtual void BeginUpdate(float);
    virtual void AttemptUpdate(float);
    virtual void OnCollision(const CCollision &);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext &);
    virtual IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    virtual IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    virtual void GetTMLocalToWorld(CMatrix &) const;
    virtual void GetPosition(CVector3 &) const;
    virtual void GetRightward(CVector3 &) const;
    virtual void GetForward(CVector3 &) const;
    virtual void GetUpward(CVector3 &) const;
    virtual int IsVisible(CDrawContext &) const;
    virtual EClsnId GetCollisionId() const;
    virtual void HandleBulletCollision(CBullet *, const CCollision &);
    virtual void SetAttachedLight(CLight *, const CVector3 &);
    virtual void SerializeSaveData();
    virtual void SetTMLocalToWorld(const CMatrix &);
    virtual void SetPosition(const CVector3 &);
    virtual void SetBasis(const CVector3 &, const CVector3 &, const CVector3 &);
    virtual void EnterLightVolume(BPDLightVolume *);
    virtual void ExitLightVolume(BPDLightVolume *);
    virtual BPDLightVolume *GetLightVolume();
    // Slots 89-104, among them overrides in the order their code has in the original.
    virtual void Init();
    virtual void SetScript(BSObject *object) { script = object; }
    virtual void SetCollisionId(EClsnId id) { collisionId = id; }
    virtual void SetDrawEnabled(bool enabled) { flags.drawEnabled = enabled; }
    virtual int GetObjectType() const { return 0; }
    virtual CVector3 GetWorldLinearVelocity() const { return velocity; }
    // The file's literals prove two more inlines here, which nothing calls out of line: one that copies a vector (which
    // vector is a guess) and one that multiplies an int by 0.01, as BIFunc_MechSetPathFlag does. Names descriptive.
    CVector3 GetVelocity() const { return velocity; }
    void SetPathFlag(int flag, int value) {
        switch (flag) {
        case 0:
        default:
            pathTurnSlowdown = value * 0.01f;
            break;
        case 1:
            flags.pathFlag1 = value != 0;
            break;
        }
    }
    virtual CStaticObject *AsStaticObject() { return this; }
    virtual const CStaticObject *AsStaticObject() const { return this; }
    virtual BSObject *GetScriptObject() const { return script; }
    virtual unsigned int IsDrawEnabled() const { return flags.drawEnabled; }
    virtual void SetLightVolumeTransitionDuration(float duration) { lightVolumes.transitionDuration = duration; }
    virtual void TranslateFromScript(const CVector3 &, const CVector3 &, EBSEventEnum);
    virtual void RotateFromScript(const CVector3 &, const CVector3 &, EBSEventEnum);
    virtual void ScaleFromScript(float, float, EBSEventEnum);
    virtual void StartMotionPlayback(int, int, EBSEventEnum);
    virtual CThrownObject *AsThrownObject() { return 0; }
    virtual CWeapon *AsWeaponObject() { return 0; }
    virtual CLight *GetAttachedLight() const { return (CLight *)attachedLight.GetSubject(); }
    virtual CTankObject *AsHierTankObject() { return 0; }
    virtual void AttemptScriptMotionUpdate(float);
    virtual void AttemptAnimMotionUpdate(float);
    virtual void AttemptPathMotionUpdate(float);
    virtual void CommitScriptMotionUpdate();
    virtual void CommitAnimMotionUpdate();
    virtual void CommitPathMotionUpdate();

    void InitMotionProperties(CStaticMesh *, int, int, int, int, int, MotionFrame *);
    void SetLocalBoundingVolume(ISceneNode::EVolumeType, IVolume *);
    void SetWorldBoundingVolume(ISceneNode::EVolumeType, IVolume *);
    void AnimUpdate(float);
    void BeginScriptMotionUpdate(float);
    void BeginAnimMotionUpdate(float);
    void BeginPathMotionUpdate(float);
    static void ExecuteDraw(CDrawContext &, void **);
    void DrawDebugInfo(CDrawContext &);
    float CalculateMovementTime(const CVector3 &, const CVector3 &);
    void PlayAnimation(int, int, int, EBSEventEnum);
    void StopMotionPlayback();
    void ResumeMotionPlayback();
    void ModifyMotionData(MotionData *);
    void SetMovementPath(int, bool, bool, float, float, float, float, BSObject *, float, bool);
    void UpdatePathMotionDestAndSpeed();
    void AttemptCollisionDamage(const CCollision &);
    void TriggerScriptEvent(unsigned short, void *, bool);
    void InitAim(bool, float);
    void FadeOut(float);
    void FadeIn(float);
    float FadeValue() const;
    // Descriptive inline tests of the script-motion bits.
    int ScriptMoving() const { return flags.scriptMoving; }
    int ScriptRotating() const { return flags.scriptRotating; }
    int ScriptScaling() const { return flags.scriptScaling; }

    struct Flags {
        Flags() : drawEnabled(1), playReverse(0), motionRelative(0) {}
        unsigned int drawEnabled : 1;    // Bit 31.
        unsigned int scriptMoving : 1;   // Bit 30; descriptive, Frontline's reading.
        unsigned int scriptRotating : 1; // Bit 29; descriptive.
        unsigned int scriptScaling : 1;  // Bit 28; set by ScaleFromScript.
        unsigned int hasMotion : 1;      // Bit 27; descriptive.
        unsigned int motionPlaying : 1;  // Bit 26: cleared by StopMotionPlayback.
        unsigned int playReverse : 1;    // Bit 25; set by PlayAnimation on a backward range.
        unsigned int allowCollisionDamage : 1; // Bit 24.
        unsigned int pathFlag1 : 1;      // Bit 23: BIFunc_MechSetPathFlag selector 1.
        unsigned int dumpObject : 1;     // Bit 22; Destroy hands the object to DestroyDumpObject.
        unsigned int attached : 1;       // Bit 21; AttemptUpdate skips script motion. Descriptive.
        unsigned int motionRelative : 1; // Bit 20; StartMotionPlayback sets it, BeginAnimMotionUpdate reads it. Descriptive.
        unsigned int aimEnabled : 1;     // Bit 19; InitAim. Descriptive.
        unsigned int unknown_low : 19;
    };
    CStaticObject *nextFree; // +0x40; the allocation factory's free list.
    CStaticObject *previousStatic, *nextStatic; // +0x44; the scene's list of static objects.
    CStaticMesh *model;     // +0x4c; drawing is skipped while it is null.
    CheckedMatrix transform; // +0x50
    float field_90;
    unsigned char unknown_94[0xa0 - 0x94];
    CAISplinePathTraversal lookTraversal; // +0xa0
    CAISplinePathTraversal pathTraversal; // +0xd0
    float pathSpeed;        // +0x100; the current speed, copied to +0x230 on commit. Descriptive.
    float pathField104;     // +0x104; SetMovementPath stores the speed argument here too.
    float pathMaxSpeed;     // +0x108; name from Frontline.
    float pathAcceleration; // +0x10c; descriptive.
    float pathTurnSlowdown; // +0x110; share of the speed lost at full yaw rate; BIFunc_MechSetPathFlag stores value / 100. Descriptive.
    ISceneNode *pathFollowTarget; // +0x114; the player while following.
    float pathFollowDistanceSquared; // +0x118
    float pathYawRate;      // +0x11c; descriptive.
    float pathPitchRate;    // +0x120; descriptive.
    float pathMaxTurnRate;  // +0x124; descriptive.
    float pathTurnAcceleration; // +0x128; descriptive.
    unsigned int pathState; // +0x12c; cleared by Init. Descriptive.
    // +0x130; the volumes for type 3 and for every other type.
    IVolume *localVolumeType3, *localVolumeType0, *worldVolumeType3, *worldVolumeType0;
    BSObject *script;       // +0x140
    unsigned char unknown_144[0x150 - 0x144];
    CVector3 animPosition;  // +0x150
    CVector3 motionStartPosition; // +0x160
    CQuaternion motionStartOrientation; // +0x170
    CQuaternion animOrientation; // +0x180
    CVector3 velocity;      // +0x190; CThrownObject limits its speed.
    CVector3 pathPosition;  // +0x1a0
    CQuaternion orientation; // +0x1b0; kept in step with the transform.
    CQuaternion scriptRotationDelta; // +0x1c0
    CQuaternion scriptTargetOrientation; // +0x1d0
    float scriptScaleTarget; // +0x1e0
    float scriptScaleBase;  // +0x1e4; starts at 1 in Init.
    float scriptMoveTime;   // +0x1e8
    float scriptRotateTime; // +0x1ec
    float scriptScaleRate;  // +0x1f0
    int scriptMoveEvent;    // +0x1f4; only the low half reaches TriggerScriptEvent.
    int scriptRotateEvent;  // +0x1f8
    int scriptScaleEvent;   // +0x1fc
    float scriptMoveStep;   // +0x200
    float scriptRotateStep; // +0x204
    float scriptScaleStep;  // +0x208
    EClsnId collisionId;    // +0x20c; CThrownObject::LimitSpeed does nothing while -1.
    float aimValue;         // +0x210; InitAim. Descriptive.
    int maxLightPriority;   // +0x214
    Flags flags;            // +0x218
    unsigned int mechFlags; // +0x21c; bits set and cleared by BIFunc_MechSetFlag.
    CVector3 pathDest;      // +0x220; steered toward by AttemptPathMotionUpdate. Name from Frontline.
    float pathPreviousSpeed; // +0x230; the speed at the start of the update. Descriptive.
    int motionEvent;        // +0x234; PlayAnimation's event.
    int motionFrame;        // +0x238
    int motionEnd;          // +0x23c
    int motionFrameCount;   // +0x240
    float motionElapsed;    // +0x244
    int motionSpeed;        // +0x248
    int motionStart;        // +0x24c
    int motionPlayEvent;    // +0x250
    int motionPlayStart;    // +0x254
    int motionKey;          // +0x258
    int motionLoop;         // +0x25c
    float motionKeyTime;    // +0x260; time into the current key. Descriptive.
    float motionRate;       // +0x264
    int motionTimer;        // +0x268
    float motionSampleRate; // +0x26c
    float motionRemaining;  // +0x270
    float motionStep;       // +0x274
    CQuaternion motionResetOrientation; // +0x278
    float dumpAge;          // +0x288; advances while the object is a dump object; the motion update stores its speed here. Descriptive.
    int motionSpeedKey;     // +0x28c; the key +0x288 was measured for. Descriptive.
    MotionFrame *motionFrames; // +0x290
    WeakPtr<CLight, 8> attachedLight; // +0x294
    unsigned char unknown_2ac[0x2b0 - 0x2ac];
    CVector3 attachedLightOffset; // +0x2b0
    CLightVolumeManager lightVolumes; // +0x2c0
    CObjectFadeManager fade; // +0x2dc
    float destructionTimer; // +0x2ec; meaning inferred from the MarkForDestruction call.
    int unknown_2f0;        // +0x2f0; the factory sets it from the template, and no known code reads it.
    unsigned char unknown_2f4[0x300 - 0x2f4];
};
typedef char StaticObjectSizeCheck[sizeof(CStaticObject) == 0x300 ? 1 : -1];
#endif
