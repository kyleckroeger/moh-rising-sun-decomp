// AI-assisted reconstruction from GR8E69; see docs/SceneObjects.md. CSoldierObject: an animated object with an AI, weapons,
// a face and speech. Method names, parameter types and slot order come from the symbols and the original tables at
// 0x802e5400; return types and member names are descriptive, or Frontline's where a comment says so.
#ifndef GAME_SOLDIER_OBJECT_H
#define GAME_SOLDIER_OBJECT_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "AnimObject.h"
#ifdef GAME_ANIMATION_TYPES
#include "AimModifier.h"
#include "AimModifierClient.h"
#endif
#include "AIDoodad.h"
#include "CharacterShadow.h"
#include "CollisionConstraints.h"
#include "JawController.h"
#include "Sphere.h"
class CAISoldierObject;
class CWeapon;
// Original enum tag; its members are unknown.
enum EFireMethod { FireMethodUnknown = 0 };
enum EMoodType { MoodUnknown = 0 }; // Frontline's tag, from its symbol for SetMood; BIFunc_SetMood passes 0-6.
enum EExpressionType { ExpressionNone = -1 }; // Named by CSoldierObject::SetExpression's symbol; members inferred.

class CSoldierObject : public CAnimObject {
  public:
#ifdef GAME_ANIMATION_TYPES
    typedef EALA::Character::AimModifier Modifier;
    typedef Modifier::Client ModifierClient;
    typedef EALA::Character::Skeleton::Partition SkeletonPartition;
#else
    // Bytes and tables of the types above, whose headers need the containers.
    struct Modifier {
        unsigned char unknown_0[0x10];
        int active;
        unsigned char unknown_14[0x16c - 0x14];
    };
    class ModifierClient {
      public:
        virtual void GetTMLocalToWorld(EAGL::Transform &) const = 0;
        virtual void GetTarget(COORD3 &) const = 0;
    };
    typedef unsigned char SkeletonPartition[0x30];
#endif
    class AimModifierClient : public ModifierClient {
      public:
        explicit AimModifierClient(CSoldierObject *s) : soldier(s) {}
        virtual void GetTMLocalToWorld(EAGL::Transform &) const;
        CSoldierObject *soldier; // +4
    };
    class AimClient : public AimModifierClient {
      public:
        explicit AimClient(CSoldierObject *s) : AimModifierClient(s) {}
        virtual void GetTarget(COORD3 &) const;
    };
    class LookAtClient : public AimModifierClient {
      public:
        explicit LookAtClient(CSoldierObject *s) : AimModifierClient(s) {}
        virtual void GetTarget(COORD3 &) const;
    };
    // Original nested enum tag; members are descriptive.
    enum Partition { PartitionNone = 0, Partition1 = 1, Partition2 = 2, Partition3 = 3 };
    struct Mutex {
        Mutex();
        unsigned char storage[28];
    };
    // What the sound library needs to read the voice's samples. Names are descriptive.
    struct LipSyncFilter {
        CSoldierObject *owner;
        int field_4, field_8;
        void (*init)(void *, int, int);
        int (*update)(void *, int, void *, void *, int);
        void (*restore)(void *);
    };

    CSoldierObject();
    virtual ~CSoldierObject();
    virtual void Destroy();
    virtual void BeginUpdate(float);
    virtual void UpdateAI(float);
    virtual void AttemptUpdate(float);
    virtual void UpdateCollisionVolumes();
    virtual void OnCollision(const CCollision &);
    virtual int Constrain(float);
    virtual void CommitUpdate();
    virtual void Draw(CDrawContext &);
    virtual IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    virtual IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    virtual void HandleBulletCollision(CBullet *, const CCollision &);
    virtual CAIDoodad *GetAIDoodad() { return &aiDoodad; }
    virtual const CAIDoodad *GetAIDoodad() const { return &aiDoodad; }
    virtual CSoldierObject *AsSoldierObject() { return this; }
    virtual const CSoldierObject *AsSoldierObject() const { return this; }
    virtual CAIObject *GetAIObject();
    virtual void SetAttachedLight(CLight *, const CVector3 &);
    virtual void SerializeSaveData();
    virtual float GetValue(const char *);
    virtual int EvaluateScript(const char *, unsigned int, const char *);
    virtual void OnLocomotionEnd();
    virtual void Init();
    virtual void CleanUp();
    virtual int SetAnimationState(const char *, int);
    virtual int SetAnimationState(const char *, EALA::Task *);
    virtual void UpdateAnimation(float);
    virtual void UpdateLocalBoundingVolume(ISceneNode::EVolumeType, const CVector3 &, const CVector3 &);
    virtual int LineAlmostCollided(CBullet *) const;
    virtual int AttachObject(CStaticObject *, char *, int);
    virtual CStaticObject *DetachObject(char *);
    virtual int GetAttachPointMatrix(char *, CMatrix *);
    virtual void OnSwordDraw();
    virtual void OnSwordSheath();
    virtual float FadeValue() const;
    virtual void FadeOut(float);
    // Slots 111-113.
    virtual int AttachObject(int, char *, int);
    virtual void GetAimTarget(CVector3 &) const;
    virtual void EnableAimModifier(bool);

    static void InitClass();
    void InitAI();
    void InitAI2();
    void TranslateFromScript(const CVector3 &, const CVector3 &, EBSEventEnum);
    int AddWeapon(int, int, int);
    int AttachMesh(CStaticMesh *, char *, int);
    void SetBulletEmitter(CStaticObject *, char *);
    void GetLookMatrix(CMatrix &);
    CStaticMesh *DetachMesh(char *);
    int EjectHelmet(CBullet *, const CCollision &);
    void GetBulletEmitterMatrix(CMatrix &);
    int GetAttachPoint(const char *);
    float GetLipsynchBlendWeight();
    void SetCurrentGag(int, int);
    void RemoveWeapons();
    void SetHeadTrans(bool);
    CWeapon *GetCurrentWeapon() const;
    CWeapon *GetWeapon(int) const;
    int GetCurrentWeaponType() const;
    bool IsCurrentWeaponReloading() const;
    // Stand-ins; see SoldierInlines.h.
    float RemovedFunction1() const;
    float RemovedFunction2() const;
    float RemovedFunction3() const;
    float RemovedFunction4() const;
    float RemovedFunction5(float) const;
    float RemovedFunction6(float) const;
    float RemovedFunction7() const;
    float RemovedFunction8() const;
    inline void SetMood(EMoodType); // SoldierInlines.h; no symbol, because every call expands it. Frontline has the function.
    void SetExpression(EExpressionType, float);
    void SetBlink(int);
    void SetUpperTranslation(const CVector3 &);
    void SetUpperXAngleDifference(float, float);
    void SetUpperZAngleDifference(float, float);
    int SetFaceAnimationState(unsigned short, int);
    void SetLipsynchBlendWeight(float);
    int ShouldDrawFlag(CDrawContext &);
    static void DrawTeamFlag(CDrawContext &, void **);
    void DrawMuzzleFlash(CDrawContext &, CWeapon *, bool);
    void *GetLipSyncFilterDef();
    static int LipSyncFilterUpdate(void *, int, void *, void *, int);
    static void LipSyncFilterInit(void *, int, int);
    static void LipSyncFilterRestore(void *);
    void SetHeadTrackPlayer(bool);
    void EnableSkeletalPartition(Partition);
    void DisableSkeletalPartition(Partition);
    int SetAnimationState(const char *, int, Partition);
    ISceneNode *GetAttachedObjectAt(char *);
    void ResumeAimModifier();
    void ResumePropAimModifier();
    void EnablePropAimModifier(bool);
    void SaveGagState();
    int FireMMG(CStaticObject *);
    void SpecifyTurnAngle(float);
    void SetCurrentWeapon(int, int, bool);
    int EjectHelmet(CVector3 &);
    void SetHelmetOffset(const CVector3 &);
#ifdef GAME_ANIMATION_TYPES
    void BindHeadMesh(EALA::Resource::Pointer<EALA::Character::Mesh>);
#endif
    int IsInAnyOtherCompartment(int);
    int FireCurrentWeapon(float, EFireMethod);
    int FireWeapon(int, const CVector3 &, const CVector3 &, float, bool);

    CAISoldierDoodad aiDoodad; // +0x2e0
    int locomotionInfo;     // +0x2ec; returned by address.
    unsigned char unknown_2f0[0x334 - 0x2f0];
    int nonVisDestructDisabled; // +0x334; the inverse of BIFunc_EnableNonVisDestruct's flag.
    int field_338; // SetObjInfo case 5 writes a boolean word.
    unsigned char unknown_33c[4];
    ActorConstraints constraints; // +0x340
    int collidedThisFrame;  // +0xb10; descriptive.
    int canBePushed;        // +0xb14
    unsigned char unknown_b18[8];
    CheckedMatrix defaultEmitterMatrix; // +0xb20
    CVector3 upperTranslation; // +0xb60; set by SetUpperTranslation.
    float upperXAngleMin;   // +0xb70; the second argument of SetUpperXAngleDifference goes to +0xb74; descriptive.
    float upperXAngleMax;   // +0xb74
    float upperZAngleMin;   // +0xb78; descriptive.
    float upperZAngleMax;   // +0xb7c
    float moveBlend;        // +0xb80; descriptive.
    CWeapon *weapons[4];    // +0xb84; CAnimatedPlayer::Init clears all four.
    unsigned char unknown_b94[0xba0 - 0xb94];
    // Eight 112-byte attach slots, up to the next member; field names are descriptive.
    struct AttachSlot {
        CStaticObject *object;
        const CMatrix *matrix;
        unsigned char unknown_8[8];
        CheckedMatrix inverse; // +0x10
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
    CheckedMatrix emitterMatrix;  // +0xf30
    unsigned char unknown_f70[4];
    int field_f74;
#ifdef GAME_ANIMATION_TYPES
    EALA::Resource::Pointer<EALA::Character::Mesh> headMesh; // +0xf78, used in Draw.
#else
    CharacterMeshView *headMesh;
#endif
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
    CVolSphere localVolumeType1, worldVolumeType1, localVolumeType2, worldVolumeType2; // +0xfd0
    int voiceHandle;        // +0x1050; -12 when no voice is playing.
    int field_1054;
    int helmetChance;       // +0x1058; a percentage. Name from Frontline.
    float helmetDamageScale; // +0x105c; name from Frontline.
    CObjectFadeManager fade; // +0x1060
    int weaponsRemoved;     // +0x1070; descriptive.
    int headTrackPlayer;    // +0x1074
    int field_1078, field_107c;
    CCharacterShadow shadow; // +0x1080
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
    AimClient aimClient;    // +0x1128
    LookAtClient lookAtClient; // +0x1130
    Modifier aimModifier;   // +0x1138; BIFunc_SuspendAiming sets its active word.
    Modifier propAimModifier; // +0x12a4; BIFunc_SuspendPropAiming sets its active word.
    Modifier headTrackModifier; // +0x1410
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
    StateDone lowerState;   // +0x15ac; the tasks of the lower and upper partitions.
    StateDone upperState;   // +0x15b8
    Mutex lipsyncMutex;     // +0x15c4
    float lipsyncBlendWeight; // +0x15e0
    int lipsynchEnabled; // +0x15e4; cached state of m_partitionLipsynch.
    int japanese;           // +0x15e8; set by BIFunc_SetJapanese.
    LipSyncFilter lipSyncFilterDef; // +0x15ec
    static SkeletonPartition m_partitionLower, m_partitionUpper, m_partitionLipsynch;
};
// The members end at +0x1604; the aligned slots round the size up.
typedef char SoldierObjectSizeCheck[sizeof(CSoldierObject) == 0x1608 ? 1 : -1];
#endif
