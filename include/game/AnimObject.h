// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. CAnimObject: a scene node with a skeleton, a mesh and
// the choreographer that animates them. Method names, parameter types and slot order come from the symbols and the
// original tables at 0x802e4468; return types and member names are descriptive, or Frontline's where a comment says so.
#ifndef GAME_ANIM_OBJECT_H
#define GAME_ANIM_OBJECT_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#if defined(GAME_WHOLE_FILE) && defined(_STLP_MAP)
// The animation members have their real types only where <map> came first. Some files' string pools prove
// that they never read the containers' headers (alarm.cpp); they and the fragments see bytes of the same size.
#define GAME_ANIMATION_TYPES
#include "CharacterMesh.h"
#endif
#include "StaticObject.h"
#include "EALATask.h"
#include "../game-containers/ChoreographerClient.h"
struct MATRIX4;
class CAnimatedVolume;
class CScreen;
namespace EAGL { class Transform; }
namespace EALA { namespace Character { struct CollisionData; } }
enum EAnimCallback { AnimCallbackUnknown = 0 };

#ifndef GAME_ANIMATION_TYPES
// The part of EALA::Character::Mesh that a fragment reads; CharacterMesh.h needs the containers. Names descriptive.
struct StaticMeshPart;
struct CharacterMeshView {
    unsigned char unknown_0[12];
    StaticMeshPart *part; // +0xc
    unsigned char unknown_10[0x30 - 0x10];
    int noSortedPass; // +0x30; the second draw command is queued only while this is zero.
};
#endif

class CAnimObject : public IMovingSceneNode, public EALA::Character::ChoreographerClient, public IGameObject {
  public:
    enum LocomotionType { LocomotionUnknown = 0 }; // Original name; its members are unknown.
    // The task a choreographer runs when a state ends: event -1 sends nothing. Member names are inferred.
    class StateDone : public EALA::Task {
      public:
        StateDone();
        virtual void Execute();
        int event;
        CAnimObject *owner;
    };
    class AO_OpcodeHandler : public EALA::Character::Opcode::Handler {
      public:
        AO_OpcodeHandler() : owner(0) {}
        virtual int Execute(EALA::Character::Opcode &);
        CAnimObject *owner;
    };

    CAnimObject();
    virtual void MarkForDestruction(int);
    virtual ~CAnimObject();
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
    virtual unsigned int IsDrawEnabled() const;
    virtual EClsnId GetCollisionId() const;
    virtual void TriggerScriptEvent(int, void *, bool);
    virtual void HandleBulletCollision(CBullet *, const CCollision &);
    virtual void Reset();
    virtual void Halt();
    virtual void ApplyForceTo(const CVector3 &, float);
    virtual void SetTMLocalToWorld(const CMatrix &);
    virtual void Move(const CVector3 &);
    virtual void Yaw(float);
    virtual void SetPosition(const CVector3 &);
    virtual void Orthonormalize();
    virtual void EnterLightVolume(BPDLightVolume *);
    virtual void ExitLightVolume(BPDLightVolume *);
    virtual BPDLightVolume *GetLightVolume();
    // The choreographer's client at +0x38.
    virtual void MoveTo(const COORD3 &, float);
    virtual COORD3 GetPosition();
    virtual float GetRotation();
    virtual void SetPosition(const COORD3 &);
    virtual void SetRotation(const float &);
    virtual void StartAnimCallback(const float &);
    virtual void UpdateAnimCallback(const float &);
    virtual void OnCycleEnd();
    // Slots 89-110.
    virtual void Init();
    virtual void Shutdown() {}
    virtual void CleanUp();
    virtual int SetAnimationState(const char *, int);
    virtual int SetAnimationState(const char *, EALA::Task *);
    virtual void UpdateAnimation(float);
    virtual void SetMoveTarget(const CVector3 &);
    virtual void SetScript(BSObject *object) { script = object; }
    virtual void UpdateLocalBoundingVolume(ISceneNode::EVolumeType, const CVector3 &, const CVector3 &) {}
    virtual int LineAlmostCollided(CBullet *) const; // An empty body that returns nothing.
    virtual void GetTMLocalToWorld(EAGL::Transform &) const;
    virtual void SetCollisionId(EClsnId id) { collisionId = id; }
    virtual CAnimObject *AsAnimObject() { return this; }
    virtual const CAnimObject *AsAnimObject() const { return this; }
    virtual BSObject *GetScriptObject() const { return script; }
    virtual CVector3 GetWorldLinearVelocity() const { return velocity; }
    // The file's literals prove another inline here, which nothing calls out of line, that copies a vector; CStaticObject
    // has the same one in the same place. Which vector is a guess, and so is the name.
    CVector3 GetVelocity() const { return velocity; }
    virtual void SetLightVolumeTransitionDuration(float duration) { lightVolumes.transitionDuration = duration; }
    virtual int AttachObject(CStaticObject *, char *, int) { return 0; }
    virtual CStaticObject *DetachObject(char *) { return 0; }
    virtual int GetAttachPointMatrix(char *, CMatrix *) { return 0; }
    virtual void OnSwordDraw() {}
    virtual void OnSwordSheath() {}
    virtual void AttachFloatingBone() {}
    virtual void DetachFloatingBone() {}
    virtual void SetAnimCallback(EAnimCallback);
    virtual float GetValue(const char *) { return 0.0f; }
    virtual int EvaluateScript(const char *, unsigned int, const char *) { return 0; }
    virtual float FadeValue() const { return 1.0f; }
    virtual void FadeOut(float) {}
    virtual void FadeIn(float) {}
    virtual void PreTransform(const CMatrix &) {}
    virtual void Transform(const CMatrix &) {}
    virtual void Rotate(const CVector3 &, float) {}
    virtual void Pitch(float) {}
    virtual void Roll(float) {}
    virtual void SetBasis(const CVector3 &, const CVector3 &, const CVector3 &) {}
#ifdef GAME_ANIMATION_TYPES
    virtual EALA::Character::Skeleton *GetSkeleton() { return &skeleton; }
#else
    virtual EALA::Character::Skeleton *GetSkeleton();
#endif

    static void InitClass(CScreen *);
    void DetectGround();
    void SetLocalBoundingVolume(ISceneNode::EVolumeType, IVolume *);
    void SetWorldBoundingVolume(ISceneNode::EVolumeType, IVolume *);
    float GetYaw() const;
    void SetYaw(float);
    void AttachToLocation(const CMatrix &, float);
    void Pathing_cb(const float &);
    void PathingFacing_cb(const float &);
    void Adjusting_cb(const float &);
    void TrackTarget_cb(const float &);
    void MoveTo(const CVector3 &, float);
    void BindLocationCollision(EALA::Character::CollisionData *);
#ifdef GAME_ANIMATION_TYPES
    void BindMesh(EALA::Resource::Pointer<EALA::Character::Mesh>);
#endif
    void BeginHurtling();
    LocomotionType DetermineLocomotionType(float, LocomotionType);
    static void DrawMesh(CDrawContext &, void **);
    static int ClipSphere(const MATRIX4 &, const COORD3 &, float, float, float &);
    void SetAttached(bool);
    void StartAnimAdjust(const CVector3 &, float, bool);

    CAnimObject *previousAnim, *nextAnim; // +0x44; the scene's list of animated objects.
    float scale;         // +0x4c; multiplies the animation's motion and bounds. Descriptive.
    int alwaysVisible;   // +0x50; IsVisible returns 1 while set. Descriptive.
#ifdef GAME_ANIMATION_TYPES
    EALA::Character::Choreographer choreographer;          // +0x54
    EALA::Character::Skeleton skeleton;                    // +0x88
    EALA::Resource::Pointer<EALA::Character::Mesh> mesh;   // +0xc8
    CMatrix *JointMatrices() const { return (CMatrix *)skeleton.matrices; }
#else
    // Bytes of the three members above, whose types need the containers.
    unsigned char choreographer[0x88 - 0x54];
    unsigned char skeleton[0xc8 - 0x88];
    CharacterMeshView *mesh;
    CMatrix *JointMatrices() const { return *(CMatrix **)(skeleton + 0x34); } // +0xbc
#endif
    unsigned char unknown_cc[4];
    CheckedMatrix transform; // +0xd0
    // +0x110; the volumes for type 3 and for every other type.
    IVolume *localVolumeType3, *localVolumeType0, *worldVolumeType3, *worldVolumeType0;
    BSObject *script;    // +0x120
    EClsnId collisionId; // +0x124
    CAnimatedVolume *animatedVolume; // +0x128
    unsigned char unknown_12c[0x130 - 0x12c];
    CVector3 moveTarget; // +0x130; SetMoveTarget stores it.
    WeakPtr<ISceneNode, 8> weakNode; // +0x140
    float yaw;           // +0x158
    int animCallback;    // +0x15c
    int pendingCallback; // +0x160
    float callbackStart; // +0x164
    float callbackLast;  // +0x168
    unsigned char unknown_16c[0x170 - 0x16c];
    CVector3 adjustTarget; // +0x170
    float adjustValue;   // +0x180; descriptive.
    int adjustBlend;     // +0x184
    int locomotionType;  // +0x188; DetermineLocomotionType's last result.
    const char *stateName; // +0x18c
    CVector3 previousPosition; // +0x190; soldier CommitUpdate copies the position here.
    CVector3 velocity;   // +0x1a0
    CVector3 animMove;   // +0x1b0
    float animRemaining; // +0x1c0
    float animStep;      // +0x1c4
    float animRate;      // +0x1c8
    float animMoveScale; // +0x1cc
    float yawCopy;       // +0x1d0; SetYaw keeps it equal to yaw.
    float yawRate;       // +0x1d4; cleared by Halt. Descriptive.
    unsigned char unknown_1d8[0x1e0 - 0x1d8];
    CVector3 committedOffset; // +0x1e0
    CQuaternion committedRotation; // +0x1f0
    CVector3 pendingOffset; // +0x200
    CQuaternion pendingRotation; // +0x210
    int onGround;        // +0x220; set by a walkable contact. Name from Frontline.
    int fallStarted;     // +0x224; set by BeginUpdate while gravity applies. Descriptive.
    int hurtling;        // +0x228; set by BeginHurtling, cleared by a landing. Descriptive.
    int animTurned;      // +0x22c; cleared by UpdateAnimation. Descriptive.
    unsigned char unknown_230[0x234 - 0x230];
    int allowAnimationTranslation; // +0x234; set by BIFunc_SetAllowAnimationTranslation.
    int attached;        // +0x238
    int attachedToLocation; // +0x23c
    float attachBlend;   // +0x240
    unsigned char unknown_244[0x250 - 0x244];
    CheckedMatrix attachLocation; // +0x250
    int moveTargetPending; // +0x290; set by SetMoveTarget, cleared by the path callbacks.
    int gravity;         // +0x294
    int groundCheck;     // +0x298
    int animMoved;       // +0x29c
    int hurtlingBlocked; // +0x2a0; BeginHurtling does nothing while set. Descriptive.
    CLightVolumeManager lightVolumes; // +0x2a4
    short groundSound;   // +0x2c0; the surface's sound index, or 40 without a surface. Descriptive.
    StateDone stateTask; // +0x2c4
    AO_OpcodeHandler opcodeHandler; // +0x2d0
    int poseEvaluated;   // +0x2d8; descriptive.
    int stateDone;       // +0x2dc; set by Init, the constructor and StateDone::Execute. Descriptive.
};
typedef char AnimObjectSizeCheck[sizeof(CAnimObject) == 0x2e0 ? 1 : -1];
#endif
