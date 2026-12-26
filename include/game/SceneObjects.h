// AI-assisted scoped reconstruction from GR8E69; see docs/Script.md.
#ifndef GAME_SCENE_OBJECTS_H
#define GAME_SCENE_OBJECTS_H
#include "SceneNode.h"
#include "AITargeting.h"
#include "StaticObject.h"
#include "AttachableObject.h"
#include "HierObject.h"
#include "TankObject.h"
#include "CMatrix.h"
#include "CQuaternion.h"
#include "LightVolumeManager.h"
#include "CVector3.h"
struct BSObject;
class IVolume;
class CWeapon;
// Original enum tag; its members are unknown.
enum EPlayerCollisionType { PlayerCollisionTypeUnknown = 0 };
EClsnId GetCollisionIDFromScriptCollisionType(EPlayerCollisionType);
enum EScriptCollisionType { ScriptCollisionTypeUnknown = 0 };
EClsnId GetCollisionIDFromScriptCollisionType(EScriptCollisionType, ETeam);
// Original enum tag; its members are unknown.
enum EFireMethod { FireMethodUnknown = 0 };
enum EExpressionType { ExpressionNone = -1 }; // Named by CSoldierObject::SetExpression's symbol; members inferred.

// Member-only views of scene-object classes reached through the ISceneNode
// casts. Each view starts at the ISceneNode subobject (the casts return it
// unadjusted) and names only the observed members; bases, virtual interfaces
// and complete sizes are not declared. Built-ins that need an inherited virtual
// convert the view back to ISceneNode without adjustment.
// The soldier's embedded jaw controller. Member names are descriptive inferences
// from the reconstructed methods.
enum EJawType { JawTypeUnknown = 0 };
class CJawController {
  public:
    CJawController();
    void Update(float);
    void SetMotionType(EJawType);
    float closeStart; // +0x00; timer value at which the closing phase starts.
    float closeEnd;   // +0x04; timer value above which the jaw is at rest.
    float riseTime;   // +0x08
    float holdTime;   // +0x0c
    float fallTime;   // +0x10
    int cyclesLeft;   // +0x14
    int cycleCount;   // +0x18
    float minValue;   // +0x1c
    float maxValue;   // +0x20
    int previousCode; // +0x24; meaning unknown.
    int currentCode;  // +0x28; meaning unknown.
    float timer;      // +0x2c
    float value;      // +0x30
    float startDelay; // +0x34
    int delaying;     // +0x38
    int type;         // +0x3c
};

class CBullet;
class CLight;
class CCollision;
class CStaticMesh;
struct COORD3;
namespace EAGL { class Transform; }
namespace EALA {
class Task;
namespace Character {
struct CollisionData;
// The record a choreographer hands its handler; names beyond the class names are descriptive.
class Opcode {
  public:
    class Handler {
      public:
        virtual int Execute(Opcode &) = 0;
    };
    unsigned short unknown_0;
    unsigned short id;        // +2
    unsigned short paramLow;  // +4
    unsigned short paramHigh; // +6
    unsigned short extra;     // +8
};
}
}
class CAnimatedVolume;
enum EAnimCallback { AnimCallbackUnknown = 0 };
class CScreen;
struct MATRIX4;
// The part of EALA::Character::Mesh that CAnimObject::Draw reads; names descriptive.
struct StaticMeshPart;
struct CharacterMeshView {
    unsigned char unknown_0[12];
    StaticMeshPart *part; // +0xc
    unsigned char unknown_10[0x30 - 0x10];
    int noSortedPass; // +0x30; the second draw command is queued only while this is zero.
};
class CAnimObject {
  public:
    void HandleBulletCollision(CBullet *, const CCollision &);
    static void InitClass(CScreen *);
    void OnCollision(const CCollision &);
    void Init();
    void CommitUpdate();
    void UpdateAnimation(float);
    void DetectGround();
    void BeginUpdate(float);
    void Yaw(float);
    void SetLocalBoundingVolume(ISceneNode::EVolumeType, IVolume *);
    void SetWorldBoundingVolume(ISceneNode::EVolumeType, IVolume *);
    IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    void TriggerScriptEvent(int, void *, bool);
    unsigned int IsDrawEnabled() const;
    EClsnId GetCollisionId() const;
    void Reset();
    void SetPosition(const CVector3 &);
    void Move(const CVector3 &);
    float GetYaw() const;
    void SetYaw(float);
    void Orthonormalize();
    void GetPosition(CVector3 &) const;
    void GetRightward(CVector3 &) const;
    void GetForward(CVector3 &) const;
    void GetUpward(CVector3 &) const;
    void EnterLightVolume(BPDLightVolume *);
    void ExitLightVolume(BPDLightVolume *);
    BPDLightVolume *GetLightVolume();
    void SetTMLocalToWorld(const CMatrix &);
    void GetTMLocalToWorld(CMatrix &) const;
    void AttemptUpdate(float);
    void AttachToLocation(const CMatrix &, float);
    COORD3 GetPosition();
    float GetRotation();
    void SetPosition(const COORD3 &);
    void SetRotation(const float &);
    void MarkForDestruction(int);
    void Destroy();
    void SetScript(BSObject *);
    void SetCollisionId(EClsnId);
    CAnimObject *AsAnimObject();
    const CAnimObject *AsAnimObject() const;
    BSObject *GetScriptObject() const;
    CVector3 GetWorldLinearVelocity() const;
    void Halt();
    void SetAnimCallback(EAnimCallback);
    void StartAnimCallback(const float &);
    void UpdateAnimCallback(const float &);
    void Pathing_cb(const float &);
    void PathingFacing_cb(const float &);
    void Adjusting_cb(const float &);
    void TrackTarget_cb(const float &);
    void OnCycleEnd();
    void MoveTo(const CVector3 &, float);
    void MoveTo(const COORD3 &, float);
    void CleanUp();
    void BindLocationCollision(EALA::Character::CollisionData *);
    int SetAnimationState(const char *, int);
    int SetAnimationState(const char *, EALA::Task *);
    void GetTMLocalToWorld(EAGL::Transform &) const;
    void ApplyForceTo(const CVector3 &, float);
    void BeginHurtling();
    void SetLightVolumeTransitionDuration(float);
    void LineAlmostCollided(CBullet *) const; // An empty body returning nothing.
    void *GetSkeleton();
    void Shutdown();
    class StateDone;
    void SetMoveTarget(const CVector3 &);
    enum LocomotionType { LocomotionUnknown = 0 }; // Original name; its members are unknown.
    LocomotionType DetermineLocomotionType(float, LocomotionType);
    int IsVisible(CDrawContext &) const;
    void Draw(CDrawContext &);
    static void DrawMesh(CDrawContext &, void **);
    static int ClipSphere(const MATRIX4 &, const COORD3 &, float, float, float &);
    void UpdateLocalBoundingVolume(ISceneNode::EVolumeType, const CVector3 &, const CVector3 &);
    int AttachObject(CStaticObject *, char *, int);
    int DetachObject(char *);
    int GetAttachPointMatrix(char *, CMatrix *);
    void OnSwordDraw();
    void OnSwordSheath();
    void AttachFloatingBone();
    void DetachFloatingBone();
    float GetValue(const char *);
    int EvaluateScript(const char *, unsigned int, const char *);
    float FadeValue() const;
    void FadeOut(float);
    void FadeIn(float);
    void PreTransform(const CMatrix &);
    void Transform(const CMatrix &);
    void Rotate(const CVector3 &, float);
    void Pitch(float);
    void Roll(float);
    void SetBasis(const CVector3 &, const CVector3 &, const CVector3 &);
    unsigned char unknown_0[0x20];
    ISceneNode::SExtent *extentMinX, *extentMaxX, *extentMinY, *extentMaxY; // +0x20
    unsigned char unknown_30[0x44 - 0x30];
    int field_44; // +0x44; cleared by Init.
    int field_48; // +0x48; cleared by Init.
    float scale;         // +0x4c; multiplies the animation's motion and bounds. Descriptive.
    int alwaysVisible;   // +0x50; IsVisible returns 1 while set. Descriptive.
    unsigned char choreographer[0x88 - 0x54]; // +0x54; EALA::Character::Choreographer methods run on it. Extent unknown.
    CMatrix *JointMatrices() const { return *(CMatrix **)(skeleton + 0x34); } // +0xbc
    unsigned char skeleton[0xc8 - 0x88]; // +0x88; GetSkeleton returns this address. Extent from the destructor.
    CharacterMeshView *mesh;      // +0xc8; an EALA::Resource::Pointer<Mesh>, released by the destructor.
    unsigned char unknown_cc[4];
    CMatrix transform;   // +0xd0
    IVolume *localVolumeType3; // +0x110
    IVolume *localVolumeType0; // +0x114
    IVolume *worldVolumeType3; // +0x118
    IVolume *worldVolumeType0; // +0x11c
    BSObject *script;    // +0x120
    int collisionId;     // +0x124
    CAnimatedVolume *animatedVolume; // +0x128
    unsigned char unknown_12c[0x130 - 0x12c];
    CVector3 moveTarget; // +0x130; SetMoveTarget stores it.
    unsigned char weakNode[0x154 + 4 - 0x140]; // +0x140; a WeakPtr<ISceneNode, 8>, from the table the constructor stores.
    float yaw;           // +0x158
    int animCallback;    // +0x15c
    int pendingCallback; // +0x160
    float callbackStart; // +0x164
    float callbackLast;  // +0x168
    unsigned char unknown_16c[0x170 - 0x16c];
    CVector3 adjustTarget; // +0x170
    float adjustValue;   // +0x180; descriptive.
    int adjustBlend;     // +0x184
    int locomotionType; // +0x188; DetermineLocomotionType's last result.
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
    int hurtling;        // +0x220; meaning inferred.
    int fallStarted;     // +0x224; set by BeginUpdate while gravity applies. Descriptive.
    int hurtlingState;   // +0x228; meaning inferred.
    int animTurned;      // +0x22c; cleared by UpdateAnimation. Descriptive.
    unsigned char unknown_230[0x234 - 0x230];
    int allowAnimationTranslation; // +0x234; set by BIFunc_SetAllowAnimationTranslation.
    int attached;        // +0x238
    int attachedToLocation; // +0x23c
    float attachBlend;   // +0x240
    unsigned char unknown_244[0x250 - 0x244];
    CMatrix attachLocation; // +0x250
    int moveTargetPending; // +0x290; set by SetMoveTarget, cleared by the path callbacks.
    int gravity;    // +0x294
    int groundCheck; // +0x298
    int animMoved;   // +0x29c
    int hurtlingBlocked; // +0x2a0; BeginHurtling does nothing while set. Descriptive.
    CLightVolumeManager lightVolumes; // +0x2a4
    short field_2c0; // +0x2c0; Init stores 40.
    int stateTask;       // +0x2c4; a CAnimObject::StateDone, passed to SetState by address: table, event, owner.
    int stateValue;      // +0x2c8
    CAnimObject *stateOwner; // +0x2cc
    class AO_OpcodeHandler : public EALA::Character::Opcode::Handler {
      public:
        virtual int Execute(EALA::Character::Opcode &);
        CAnimObject *owner; // +4
    } opcodeHandler; // +0x2d0; class name from _vt.Q211CAnimObject16AO_OpcodeHandler.
    int poseEvaluated;   // +0x2d8; descriptive.
    int stateDone; // +0x2dc; set by Init, the constructor and StateDone::Execute. Descriptive.
    void SetAttached(bool);
    void StartAnimAdjust(const CVector3 &, float, bool);
};

class CAISoldierObject;
class CSoldierObject {
  public:
    static void InitClass();
    // A short list reset by clearing the count at +8; the name is descriptive.
    struct VolumeList {
        unsigned char unknown_0[8];
        int count;
        unsigned char unknown_c[0x18 - 0xc];
        void Clear() { count = 0; }
    };
    void BeginUpdate(float);
    void Init();
    void InitAI();
    void InitAI2();
    CAIObject *GetAIObject();
    void AttemptUpdate(float);
    void CommitUpdate();
    void UpdateLocalBoundingVolume(ISceneNode::EVolumeType, const CVector3 &, const CVector3 &);
    IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    void SetAttachedLight(CLight *, const CVector3 &);
    void TranslateFromScript(const CVector3 &, const CVector3 &, EBSEventEnum);
    int AddWeapon(int, int, int);
    int AttachObject(int, char *, int);
    int AttachObject(CStaticObject *, char *, int);
    int AttachMesh(CStaticMesh *, char *, int);
    void SetBulletEmitter(CStaticObject *, char *);
    void OnSwordDraw();
    void OnSwordSheath();
    void GetLookMatrix(CMatrix &);
    void CleanUp();
    CStaticObject *DetachObject(char *);
    CStaticMesh *DetachMesh(char *);
    void OnCollision(const CCollision &);
    void HandleBulletCollision(CBullet *, const CCollision &);
    int EjectHelmet(CBullet *, const CCollision &);
    void GetBulletEmitterMatrix(CMatrix &);
    int GetAttachPoint(const char *);
    int GetAttachPointMatrix(char *, CMatrix *);
    void FadeOut(float);
    float FadeValue() const;
    void EnableAimModifier(bool);
    float GetLipsynchBlendWeight();
    void SetCurrentGag(int, int);
    void OnLocomotionEnd();
    void Destroy();
    CAIDoodad *GetAIDoodad();
    const CAIDoodad *GetAIDoodad() const;
    CSoldierObject *AsSoldierObject();
    const CSoldierObject *AsSoldierObject() const;
    void Draw(CDrawContext &);
    void RemoveWeapons();
    // Each client holds its soldier at +4; only the symbols' methods are declared.
    class AimModifierClient {
      public:
        void GetTMLocalToWorld(EAGL::Transform &) const;
        unsigned char unknown_0[4];
        CSoldierObject *soldier; // +4
    };
    class AimClient {
      public:
        void GetTarget(COORD3 &) const;
        unsigned char unknown_0[4];
        CSoldierObject *soldier; // +4
    };
    class LookAtClient {
      public:
        void GetTarget(COORD3 &) const;
        unsigned char unknown_0[4];
        CSoldierObject *soldier; // +4
    };
    // Original nested enum tag; members are descriptive.
    enum Partition { PartitionNone = 0, Partition1 = 1, Partition2 = 2, Partition3 = 3 };
    unsigned char unknown_0[0x120];
    BSObject *scriptObject; // +0x120
    unsigned char unknown_124[0x1a8 - 0x124];
    float fallSpeed;        // +0x1a8; descriptive: OnCollision only counts a ground check once it is not positive.
    unsigned char unknown_1ac[0x220 - 0x1ac];
    int groundCheckPending; // +0x220
    unsigned char unknown_224[4];
    int groundCheckState;   // +0x228; cleared before the ground-check event.
    unsigned char unknown_22c[0x2c0 - 0x22c];
    short groundSound;      // +0x2c0; descriptive: the surface's sound index, or 40 without a surface.
    unsigned char unknown_2c2[0x2e0 - 0x2c2];
    unsigned char aiDoodad[0x2ec - 0x2e0]; // +0x2e0; a CAISoldierDoodad.
    int locomotionInfo;     // +0x2ec; returned by address.
    unsigned char unknown_2f0[0x334 - 0x2f0];
    int nonVisDestructDisabled; // +0x334; the inverse of BIFunc_EnableNonVisDestruct's flag.
    int field_338; // SetObjInfo case 5 writes a boolean word.
    unsigned char unknown_33c[4];
    int clsnConstraints;    // +0x340; start of a CClsnConstraintsBase of unestablished extent.
    VolumeList volumeLists[3]; // +0x344
    unsigned char unknown_38c[0xb10 - 0x38c];
    int collidedThisFrame;  // +0xb10; descriptive.
    int canBePushed;        // +0xb14
    unsigned char unknown_b18[8];
    CMatrix defaultEmitterMatrix; // +0xb20
    CVector3 upperTranslation; // +0xb60; set by SetUpperTranslation.
    float upperXAngleMin;   // +0xb70; the second argument of SetUpperXAngleDifference goes to +0xb74; descriptive.
    float upperXAngleMax;   // +0xb74
    float upperZAngleMin;   // +0xb78; descriptive.
    float upperZAngleMax;   // +0xb7c
    float moveBlend;        // +0xb80; descriptive.
    CWeapon *weapons[1];    // +0xb84; slot table, indexed by slot number (extent unknown).
    unsigned char unknown_b88[0xba0 - 0xb88];
    // Eight 112-byte attach slots, up to the next member; field names are descriptive.
    struct AttachSlot {
        CStaticObject *object;
        const CMatrix *matrix;
        unsigned char unknown_8[8];
        CMatrix inverse; // +0x10
        const char *name; // +0x50; set by GetAttachPoint.
        unsigned char unknown_54[4];
        int active;      // +0x58
        int keepObject;  // +0x5c
        int hasInverse;  // +0x60
        int addToScene;  // +0x64
        int owned;       // +0x68
        unsigned char unknown_6c[4];
        // Above word alignment, inferred: only then do indexed members compile as
        // (this + i * 112) + offset, as they do in the original.
    } __attribute__((aligned(8))) attachSlots[8]; // +0xba0
    int currentWeaponSlot;  // +0xf20
    int emitterActive;      // +0xf24
    int emitterSlot;        // +0xf28
    unsigned char unknown_f2c[4];
    CMatrix emitterMatrix;  // +0xf30
    unsigned char unknown_f70[4];
    int field_f74;
    CharacterMeshView *headMesh; // +0xf78, used in Draw.
    // Facial-expression blend state written by BIFunc_SetExpression; names are descriptive.
    struct ExpressionState {
        int current;        // +0xf7c
        int pending;        // +0xf80
        float currentBlend; // +0xf84
        float pendingBlend; // +0xf88
        float currentTime;  // +0xf8c
        float pendingTime;  // +0xf90
        float currentRate;  // +0xf94
        float pendingRate;  // +0xf98
    } expression;
    // Blink timing written by BIFunc_SetBlinkState; names are descriptive.
    float blinkTimer;       // +0xf9c
    float blinkMinInterval; // +0xfa0
    float blinkMaxInterval; // +0xfa4
    float blinkCloseTime;   // +0xfa8
    float blinkHoldTime;    // +0xfac
    float blinkOpenTime;    // +0xfb0
    unsigned char unknown_fb4[4];
    float blinkPhaseEnd[3]; // +0xfb8; running totals of the open, close and hold times.
    int faceAnimationPending; // +0xfc4
    unsigned short faceAnimationState; // +0xfc8
    unsigned char unknown_fca[0xfd0 - 0xfca];
    unsigned char localVolumeType1[0xff0 - 0xfd0]; // +0xfd0; a volume returned by address.
    unsigned char worldVolumeType1[0x1010 - 0xff0]; // +0xff0
    unsigned char localVolumeType2[0x1030 - 0x1010]; // +0x1010
    unsigned char worldVolumeType2[0x1050 - 0x1030]; // +0x1030
    int voiceHandle;        // +0x1050; -12 when no voice is playing.
    int field_1054;
    int helmetChance;       // +0x1058; a percentage. Name from Frontline.
    float helmetDamageScale; // +0x105c; name from Frontline.
    unsigned char fadeStorage[0x1070 - 0x1060]; // +0x1060; a CObjectFadeManager. Extent bounded.
    int weaponsRemoved;     // +0x1070; descriptive.
    int headTrackPlayer;    // +0x1074
    int field_1078, field_107c;
    unsigned char shadowStorage[0x10a8 - 0x1080]; // +0x1080; CCharacterShadow methods run on it. Extent bounded.
    CJawController jaw;     // +0x10a8
    int field_10e8;
    int mmgFired;           // +0x10ec
    CStaticObject *mountedGun; // +0x10f0
    CWeapon *otherWeapon;   // +0x10f4; destroyed apart from the slot table.
    float hitTimer;         // +0x10f8; name from Frontline.
    int hitCount;           // +0x10fc; name from Frontline.
    signed char headTransState; // +0x1100
    unsigned char unknown_1101[0x1110 - 0x1101];
    CVector3 field_1110;
    int fireJoint;           // +0x1120
    int propJoint; // +0x1124
    unsigned char unknown_1128[0x1138 - 0x1128];
    unsigned char aimModifier[0x1148 - 0x1138]; // +0x1138; EALA::Character::AimModifier methods run on it.
    int aimSuspended;       // +0x1148; set by BIFunc_SuspendAiming.
    unsigned char unknown_114c[0x12a4 - 0x114c];
    unsigned char propAimModifier[0x12b4 - 0x12a4]; // +0x12a4
    int propAimSuspended;   // +0x12b4; set by BIFunc_SuspendPropAiming.
    unsigned char unknown_12b8[0x1410 - 0x12b8];
    unsigned char headTrackModifier[0x157c - 0x1410]; // +0x1410; first bytes an AimModifier. Extent bounded.
    int turnAnglePending;   // +0x157c
    float turnAngle;        // +0x1580
    int savedGagState[3];   // +0x1584; filled by SaveGagState from the choreographer client.
    float savedGagTime;     // +0x1590
    int currentGag;         // +0x1594
    int currentGagType;     // +0x1598
    float lipSyncSum;       // +0x159c; absolute sample values since the last update.
    float lipSyncSamples;   // +0x15a0; samples since the last update.
    int flagTeam;           // +0x15a4; -1 when the soldier carries no flag.
    CAISoldierObject *aiObject; // +0x15a8
    // Two state-done records like CAnimObject's stateTask/stateValue/stateOwner: one for the
    // lower partition and one for the upper.
    struct PartitionState {
        int task;     // passed to SetState by address
        int value;
        CSoldierObject *owner;
    };
    PartitionState lowerState; // +0x15ac
    PartitionState upperState; // +0x15b8
    unsigned char lipsyncMutex[0x15e0 - 0x15c4]; // +0x15c4; passed to MUTEX_lock.
    float lipsyncBlendWeight; // +0x15e0
    int lipsynchEnabled; // +0x15e4; cached state of m_partitionLipsynch.
    int japanese;           // +0x15e8; set by BIFunc_SetJapanese.
    unsigned char lipSyncFilterDef[0x1c54 - 0x15ec]; // +0x15ec; returned by address. Extent bounded.
    float reloadTimer;      // +0x1c54; reset to -1 by BIFunc_BotDoneReloading.
    float GetValue(const char *);
    void LineAlmostCollided(CBullet *) const;
    void SerializeSaveData();
    void SetHeadTrans(bool);
    CWeapon *GetCurrentWeapon() const;
    CWeapon *GetWeapon(int) const;
    int GetCurrentWeaponType() const;
    bool IsCurrentWeaponReloading() const;
    void SetExpression(EExpressionType, float);
    void SetBlink(int);
    void SetUpperTranslation(const CVector3 &);
    void SetUpperXAngleDifference(float, float);
    void SetUpperZAngleDifference(float, float);
    int SetFaceAnimationState(unsigned short, int);
    static unsigned char m_partitionLower[0x30], m_partitionUpper[0x30], m_partitionLipsynch[0x30];
    void SetLipsynchBlendWeight(float);
    int ShouldDrawFlag(CDrawContext &);
    static void DrawTeamFlag(CDrawContext &, void **);
    void DrawMuzzleFlash(CDrawContext &, CWeapon *, bool);
    void *GetLipSyncFilterDef();
    static int LipSyncFilterUpdate(void *, int, void *, void *, int);
    static void LipSyncFilterInit(void *, int, int);
    static void LipSyncFilterRestore(void *);
    int EvaluateScript(const char *, unsigned int, const char *);
    void UpdateCollisionVolumes();
    int Constrain(float);
    void UpdateAnimation(float);
    int SetAnimationState(const char *, int);
    int SetAnimationState(const char *, EALA::Task *);
    void SetHeadTrackPlayer(bool);
    void EnableSkeletalPartition(Partition);
    void DisableSkeletalPartition(Partition);
    int SetAnimationState(const char *, int, Partition);
    ISceneNode *GetAttachedObjectAt(char *);
    void ResumeAimModifier();
    void ResumePropAimModifier();
    void EnablePropAimModifier(bool);
    void SaveGagState();
    void GetAimTarget(CVector3 &) const;
    void UpdateAI(float);
    int FireMMG(CStaticObject *);
    void SpecifyTurnAngle(float);
    void SetCurrentWeapon(int, int, bool);
    int EjectHelmet(CVector3 &);
    void SetHelmetOffset(const CVector3 &);
    int IsInAnyOtherCompartment(int);
    int FireCurrentWeapon(float, EFireMethod);
    int FireWeapon(int, const CVector3 &, const CVector3 &, float, bool);
};

// Inline in the original: the soldier's current weapon slot as a scene node.
inline ISceneNode *CurrentWeaponNode(CSoldierObject *soldier) { return (ISceneNode *)soldier->weapons[soldier->currentWeaponSlot]; }

class TriggerObject;
unsigned int AssetCRC(char *);
int *CreateRootHierObject(TriggerObject *, int, int, int);
void CreateSubHierObject(CHierObject *, int, int, unsigned int, int, int);
void CreateSubHierAnimObject(CHierObject *, int, int, unsigned int, int, int, int);
int *CreateObject(TriggerObject *, int, int, int, void *);

// Scoped view of a bounding volume; only the centre at +0x40 is read.
struct BoundingVolumeView {
    unsigned char unknown_0[0x40];
    CVector3 center;
};
// Static creators; the returned nodes are used through the scene-node tables.
// Projector.h supplies the fuller view to the attachment unit.
#ifndef GAME_PROJECTOR_H
class CProjector {
  public:
    static IMovingSceneNode *Create(unsigned int, bool);
};
#endif
class CGlare {
  public:
    static IMovingSceneNode *Create(int, bool);
};

#include "AnimShape.h"

#include "DecalManager.h"

#include "Color.h"

// Static screen-fade entry points.
class CFader {
  public:
    static void Flash(CColor, float, float);
    static void FadeIn(CColor, float);
    static void FadeOut(CColor, float);
    static CColor BLACK;
};

// Static motion-blur control.
#include "MotionBlur.h"

// Virtual-interface view of the animated-object tables (slots 89-113 after the
// IMovingSceneNode slots), in the order of the original CSoldierObject table.
// Names come from the symbols in each slot; return and parameter types beyond
// the symbols are placeholders. It declares no storage: callers convert the
// scene-node pointers they already hold, which point at the same object.
namespace EALA { class Task; }
namespace EAGL { class Transform; }
class CAnimObjectInterface : public IMovingSceneNode {
  public:
    virtual void Init();
    virtual void Shutdown();
    virtual void CleanUp();
    virtual int SetAnimationState(const char *, int);
    virtual int SetAnimationState(const char *, EALA::Task *);
    virtual void UpdateAnimation(float);
    virtual void SetMoveTarget(const CVector3 &);
    virtual void SetScript(BSObject *);
    virtual void UpdateLocalBoundingVolume(ISceneNode::EVolumeType, const CVector3 &, const CVector3 &);
    virtual int LineAlmostCollided(CBullet *) const;
    virtual void GetTMLocalToWorld(EAGL::Transform &) const;
    virtual int AttachObject(CStaticObject *, char *, int);
    virtual int DetachObject(char *);
    virtual int GetAttachPointMatrix(char *, CMatrix *);
    virtual void OnSwordDraw();
    virtual void OnSwordSheath();
    virtual void AttachFloatingBone();
    virtual void DetachFloatingBone();
    virtual void SetAnimCallback(EAnimCallback);
    virtual float FadeValue() const;
    virtual void FadeOut(float);
    virtual void FadeIn(float);
    virtual int AttachObject(int, char *, int);
    virtual void GetAimTarget(CVector3 &) const;
    virtual void EnableAimModifier(bool);
};

#endif
