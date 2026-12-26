// AI-assisted reconstruction from GR8E69; see docs/PlayerObject.md, docs/CameraShake.md and docs/Paths.md. The one
// definition of CPlayerObject. Its methods, their parameters and the nested class names come from the symbols, and the
// virtuals follow the original table. The members with constructors are proven by the original constructor. Member names and
// return types are inferred, or Frontline's where a comment says so.
#ifndef GAME_PLAYER_OBJECT_H
#define GAME_PLAYER_OBJECT_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "CMatrix.h"
#include "SceneNode.h"
#include "AIDoodad.h"
#include "AnimatedPlayer.h"
#include "Box.h"
#include "Camera.h"
#include "Capsule.h"
#include "CollisionConstraints.h"
#include "HeadsUpDisplay.h"
#include "HearingVolume.h"
#include "BSGameObjects.h"
#include "PlayerWeaponObject.h"
#include "Weapon.h"
class CAIObject;
class CAISplinePath;
class CScreen;
class CSprite;
class CStaticObject;
struct BS_STRUCT_HitByBulletInfo_struct;
struct SMPPlayerData;

// Whole files emit their own weak copies; a fragment refers to those of the whole files.
#ifndef GAME_WHOLE_FILE
extern template class WeakPtr<ISceneNode, 8>;
extern template class WeakPtr<CPlayerObject, 8>;
#endif
extern "C" void *DWI_alloc(const char *, int, int);

// As ActorConstraints, with 128 floor contacts. The name is descriptive.
struct PlayerConstraints : public CClsnConstraintsBase {
    unsigned char unknown_4c[4];
    SClsnConstraint firstStorage[128], secondStorage[16];
    ActorContact actorStorage[16];
    explicit PlayerConstraints(ISceneNode *node) : CClsnConstraintsBase(node) {
        first.UseBuffer(firstStorage, 128);
        second.UseBuffer(secondStorage, 16);
        actors.UseBuffer(actorStorage, 16);
    }
};
typedef char PlayerConstraintsSizeCheck[sizeof(PlayerConstraints) == 0x9d0 ? 1 : -1];

// Scoped view of the mounted gun the player holds; names are descriptive.
struct MountedGunView {
    unsigned char unknown_0[0x210];
    float zoomFov;           // +0x210
    unsigned char unknown_214[0x218 - 0x214];
    unsigned int flags;      // +0x218; bit 19 enables the zoom limit.
};

class CPlayerObject : public IMovingSceneNode {
  public:
    typedef CCamera::Matrix Matrix; // CMatrix, except in the constructor's fragment.
    static void *operator new(unsigned int);
    static void operator delete(void *);

    // 36 bytes: eight floats, then the table pointer at +32 (the class declares its
    // data before its virtual destructor). Field names are descriptive.
    class CCameraShake {
      public:
        float current;     // Intensity now.
        float target;      // Twice the requested intensity.
        float scale;       // 1 / intensity at the last SetShake (1 when none).
        float field_0c;
        float fadeTime;    // Ramp time used when the duration expires.
        float duration;    // 100000 means no automatic stop.
        float elapsed;
        float rate;        // Intensity change per update step; 0 when settled.
        bool IsActive() const { return rate != 0.0f || current != 0.0f; } // Name inferred.
        CCameraShake();
        virtual ~CCameraShake();
        void SetShake(float, float, float, float);
        void SetShake(float, float);
        void Evaluate(float &, float &);
        void Update(float);
    };

    // Turns the player's aim toward a target.
    class AimAdjust {
      public:
        AimAdjust() : node(0), field_40(0), active(0) {}
        void Enable();
        void UpdateTarget(const CCamera &);
        void UpdatePlayer(float &, float &, const CCamera &);
        void Disable() { // Name descriptive.
            active = 0;
            node.Assign(0);
            field_40 = 0;
        }
        WeakPtr<ISceneNode, 8> node;
        unsigned char unknown_18[8];
        CVector3 target;         // +0x20
        CVector3 lastTarget;     // +0x30
        int field_40;            // +0x40
        int active;              // +0x44
        unsigned char unknown_48[8];
    };
    // Turns the player's view to a node or a point for a time.
    class LookAtTarget {
      public:
        LookAtTarget() : node(0), active(0) {}
        void UpdatePlayer(const CMatrix &, float &, float &, float);
        void Enable(ISceneNode *, float);
        void Enable(const CVector3 &, float);
        void Disable(); // Inline, but player.cpp defines it after its callers.
        WeakPtr<ISceneNode, 8> node;
        unsigned char unknown_18[8];
        CVector3 target;         // +0x20
        float time;              // +0x30
        int active;              // +0x34
        unsigned char unknown_38[8];
    };
    // Finds the node the player looks at and names it on the display.
    class TargetFind {
      public:
        TargetFind() : player(0), chosen(0), count(0), enabled(0), hudState(0) {
            for (int i = 0; i < 8; ++i) {
                TargetInfo &target = targets[i];
                target.node.Assign(0);
                target.distance = 9999.0f;
                target.flag = 0;
            }
            changed = 0;
        }
        void Enable(CPlayerObject *);
        int AddTarget(ISceneNode *, CVector3 &, float, unsigned char);
        void DetectTargets(CMatrix &);
        void ChooseTarget();
        void ClearTargets();
        WeakPtr<CPlayerObject, 8> player;
        WeakPtr<ISceneNode, 8> chosen; // +0x18
        TargetInfo targets[8];       // +0x30
        int count;               // +0x1b0
        unsigned char unknown_1b4[12];
        CVector3 field_1c0;      // +0x1c0
        int enabled;             // +0x1d0
        unsigned char changed;   // +0x1d4; cleared when nothing is chosen.
        unsigned char unknown_1d5[10];
        unsigned char hudState;  // +0x1df; 2 once the display has the chosen target's name.
    };

    struct Flags {
        bool pitchWhileMounted : 1; // Bit 31; name inferred from SetTMLocalToWorld.
        bool hideWeapon : 1;    // Bit 30: IsDrawEnabled answers no while set; name inferred.
        bool headingOverride : 1; // Bit 29: GetHeading reads +0x1c8c; name inferred.
        bool fallingDamage : 1; // Bit 28: SetFallingDamageState.
        bool flag27 : 1;
        unsigned int canCrouch : 1;     // Bit 26: BIFunc_PlayerCanCrouch.
        bool motionShake : 1;   // Bit 25: set by DoMotionShake for a positive amount.
        bool flag24 : 1;
        unsigned int wielding : 1;      // Bit 23: BIFunc_SetPlayerWielding.
        bool triggerChecks : 1; // Bit 22: BIFunc_TogglePlayerVsTriggerChecks.
        unsigned int superAimMode : 1;  // Bit 21: BIFunc_PlayerSuperAimMode.
        unsigned int bit20 : 1;
        bool bit19 : 1;
        bool bit18 : 1;
        bool bit17 : 1;
        bool mmgFreeDown : 1; // MMGDontRestrictAimDown.
        bool mmgRotateWithMech : 1; // MMGRotatesWithMech.
        bool bit14 : 1;
        bool flag13 : 1;
        bool flag12 : 1;
        unsigned int invincible : 1;    // Bit 11: BIFunc_MakePlayerInvincible.
        unsigned int unknown_low : 11;
    };
    struct PathFlagBits {
        bool unknown_31 : 1;
        bool peekAllowed : 1;   // Bit 30; set for a floor contact too.
        bool bit29 : 1;         // Bit 29; a shallower contact.
        bool bit28 : 1;
        bool bit27 : 1;
        bool bit26 : 1;
        bool bit25 : 1;
        bool binoculars : 1;    // Bit 24: BIFunc_UseBinoculars.
        bool climbing : 1;      // Bit 23: SetClimbingState.
        bool crouched : 1;      // Bit 22; names from Frontline.
        bool crouching : 1;     // Bit 21.
        bool peeking : 1;       // Bit 20.
        bool bit19 : 1;
        bool bit18 : 1;
        bool bit17 : 1;
        bool climbCleared : 1;  // Bit 16: cleared when climbing starts.
        bool meleeImmune : 1;   // Bit 15: BIFunc_CanMeleeTarget returns 0.
        bool noShells : 1;      // Bit 14: suppresses BIFunc_PlayerEjectShell.
        bool peekStarted : 1;   // Bit 13.
        bool bit12 : 1;
        bool bit11 : 1;
        bool bit10 : 1;
        bool mmgBlocked : 1;    // Bit 9: skips BIFunc_AttachPlayerToMountedMachineGun in multiplayer.
        unsigned int unknown_8_0 : 9;
    };
    CPlayerObject();
    virtual ~CPlayerObject();
    virtual void BeginUpdate(float);
    virtual void UpdateAI(float);
    virtual void AttemptUpdate(float);
    virtual void UpdateCollisionVolumes();
    virtual void OnCollision(const CCollision &);
    virtual int Constrain(float);
    virtual void CommitUpdate();
    virtual void PostUpdate(float);
    virtual void Draw(CDrawContext &);
    virtual IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    virtual IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    virtual void GetTMLocalToWorld(CMatrix &) const;
    virtual void GetPosition(CVector3 &) const;
    virtual void GetCentroid(CVector3 &) const;
    virtual void GetRightward(CVector3 &) const;
    virtual void GetForward(CVector3 &) const;
    virtual void GetUpward(CVector3 &) const;
    virtual int IsVisible(CDrawContext &) const;
    virtual unsigned int IsDrawEnabled() const;
    virtual EClsnId GetCollisionId() const;
    virtual void TriggerScriptEvent(int, void *, bool);
    virtual void HandleBulletCollision(CBullet *, const CCollision &);
    virtual CAIObject *GetAIObject();
    virtual void Reset();
    virtual void Halt();
    virtual void ApplyForceTo(const CVector3 &, float);
    virtual void SetTMLocalToWorld(const CMatrix &);
    virtual void PreTransform(const CMatrix &);
    virtual void Transform(const CMatrix &);
    virtual void Move(const CVector3 &);
    virtual void Rotate(const CVector3 &, float);
    virtual void Pitch(float);
    virtual void Roll(float);
    virtual void Yaw(float);
    virtual void SetPosition(const CVector3 &);
    virtual void SetBasis(const CVector3 &, const CVector3 &, const CVector3 &);
    virtual void Orthonormalize();
    virtual void EnterLightVolume(BPDLightVolume *);
    virtual void ExitLightVolume(BPDLightVolume *);
    virtual void SetLightVolumeTransitionDuration(float);
    virtual void SetScript(BSObject *);
#ifdef GAME_WHOLE_FILE // In the order in which player.cpp has them.
    virtual BSObject *GetScriptObject() const { return script; }
    virtual CAIDoodad *GetAIDoodad() { return &aiDoodad; }
    virtual const CAIDoodad *GetAIDoodad() const { return &aiDoodad; }
    virtual CPlayerObject *AsPlayerObject() { return this; }
    virtual const CPlayerObject *AsPlayerObject() const { return this; }
    virtual void SetCollisionId(EClsnId id) { collisionId = id; }
    virtual CVector3 GetWorldLinearVelocity() const { return velocity; }
    virtual const char *GetName() { return name; }
    virtual unsigned char GetPlayerIndex() { return playerIndex; }
    virtual int GetTeam() { return team; }
    virtual void Destroy() { delete (ISceneNode *)this; }
    // Stand-ins; see player.cpp. The class's inlines end with 1, 1, 1, 0, 0, 1, which nothing uses.
    float RemovedInline1() const { return 1.0f; }
    float RemovedInline2() const { return 1.0f; }
    float RemovedInline3(float value) const { return value == 1.0f ? 0.0f : value; }
    float RemovedInline4(float value) const { return value == 0.0f ? 1.0f : value; }
#else
    virtual BSObject *GetScriptObject() const;
    virtual CAIDoodad *GetAIDoodad();
    virtual const CAIDoodad *GetAIDoodad() const;
    virtual CPlayerObject *AsPlayerObject();
    virtual const CPlayerObject *AsPlayerObject() const;
    virtual void SetCollisionId(EClsnId);
    virtual CVector3 GetWorldLinearVelocity() const;
    virtual const char *GetName();
    virtual unsigned char GetPlayerIndex();
    virtual int GetTeam();
    virtual void Destroy();
#endif

    void SetPlayersMountedMGPositions(CMatrix *);
    int GetCurrentWeaponClipAmoCount() const;
    int GetCurrentWeaponReserveAmoCount() const;
    float GetHitpoints() const;
    void ReInit();
    void Init();
    void InitAI();
    void CleanUp();
    static void InitClass(CScreen *, CCamera *);
    void BeginStand();
    void BeginCrouch();
    void UpdateDeathSequence(float);
    void PeekLeftRight();
    void ShakeCamera(float &, float &, float);
    void HitPickup(CStaticObject *);
    void UpdateHeight(float);
    void StartPlayerCrouched();
    void PlaySounds(bool, bool, float, float);
    void AttemptUpdateFacing(float);
    void PeekUp(float);
    void DuckDown(float);
    float GetHeading();
    void SetClimbingState(bool);
    void TransitionFOV(float, float);
    void MoveOnPath(CAISplinePath *, CAISplinePath *, float);
    void UpdateMovePath(float);
    void *GetCurrentBulletSprite() const;
    CPlayerWeaponObject *AddPlayerWeapon(int);
    void StoreSaveData();
    void RestoreSaveData();
    void EjectMountedMGShell();
    void SetFinishedLevelData();
    void StopPath();
    void SetCameraShake(float, float, float, float);
    void StartCameraShake(float, float);
    void StopCameraShake(float);
    void StartBackgroundCameraShake(float, float);
    void StopBackgroundCameraShake(float);
    void DoMotionShake(float, float);
    CWeapon *GetCurrentWeapon() const;
    void FireMyWeapon(float);
    void SetFallingDamageState(bool);
    void HandleLookatTrigger(BSObject *, float, float);
    CPlayerWeaponObject *GetCurrentPlayerWeapon() const;
    CPlayerWeaponObject *GetWeaponByCRC(int) const;
    void SetUsingMountedMachineGun(bool, CStaticObject *);
    void SetHideWeapon(bool);
    void FreeBinocularOverlay();
    void SetZoom(float);
    void Respawn();
    void SetHealthMax();
    void InitMultiplayer(SMPPlayerData *, bool);
    int CanPlayerSwitchWeapon();
    bool IsPlayerCrouching() const;
    int IsInvincible() const;
    void SetMPShotLocation(BS_STRUCT_HitByBulletInfo_struct *);
    void StartDeathSequence();
    void DropMPDumpObject();
    int CycleWeapon(int, int);
    int GetNumGrenades() const;
    void ThrowGrenade(float);
    void ResetGrenadeCount(int);
    void SetDetonationTimeForPlayerTurret(float);
    int SetWeaponEnable(int, bool);

    CAIPlayerDoodad aiDoodad; // +0x38
    CAIObject *aiObject;     // +0x44
    unsigned char unknown_48[0x50 - 0x48];
    Matrix localToWorld; // +0x50
    Matrix cameraMatrix; // +0x90
    IVolume *localBox;       // +0xd0; volume type 3. IsVisible transforms it into worldBox.
    IVolume *worldBox;       // +0xd4
    unsigned char unknown_d8[0xe0 - 0xd8];
    CVolBox localBoxVolume;  // +0xe0; the extents and constructor arguments of these four are from the original constructor.
    CVolBox worldBoxVolume;  // +0x130
    CVolCapsule localCapsule; // +0x180; the volume for types 0-2.
    CVolCapsule worldCapsule; // +0x1d0
    BSObject *script;        // +0x220
    unsigned char unknown_224[0x230 - 0x224];
    CVector3 velocity;       // +0x230
    CVector3 acceleration;   // +0x240; cleared with the velocity by Halt.
    CVector3 force;          // +0x250; written by ApplyForceTo.
    CVector3 position;       // +0x260
    float field_270;         // +0x270
    float yaw;               // +0x274
    float pitch;             // +0x278
    float angularVelocityX, angularVelocityZ; // +0x27c, +0x280 in AttemptUpdateFacing.
    float field_284;         // +0x284
    float field_288;         // +0x288
    float field_28c;         // +0x28c; cleared by Halt.
    PlayerConstraints constraints; // +0x290
    CHearingVolume hearing;  // +0xc60; whizzing bullets.
    unsigned char unknown_d38[8];
    float field_d40;         // +0xd40
    union {
        unsigned int pathFlags; // +0xd44; bit 19 enables path movement, bit 27 is set while aiming.
        PathFlagBits pathBits;
    };
    int field_d48;           // +0xd48
    Flags flags;
    float field_d50;         // +0xd50
    float spawnProtectTime;  // +0xd54; Respawn sets it. While positive it blocks damage in coop and multiplayer and the HUD flashes the health meter. Name inferred.
    CCameraShake cameraShake;
    CCameraShake backgroundShake;
    float motionShakeAmount, motionShakeRate, motionShakeTime;

    unsigned char unknown_dac[4];
    CVector3 cameraOffset;   // +0xdb0; SetTMLocalToWorld builds the camera matrix from it.
    float field_dc0;         // +0xdc0
    unsigned char unknown_dc4[0xdd0 - 0xdc4];
    CVector3 field_dd0;      // +0xdd0; only the constructor touches it.
    CVector3 peekBase;       // +0xde0; names from Frontline.
    CVector3 peekRight;      // +0xdf0
    CAISplinePath *movePath, *lookPath; // +0xe00, +0xe04
    float pathParameter, pathRate; // +0xe08, +0xe0c
    float field_e10;         // +0xe10
    float mmgYawLimit, mmgPitchLimit; // +0xe14, +0xe18
    float field_e1c, field_e20; // Cleared on release.
    unsigned char unknown_e24[0xe2c - 0xe24];
    float field_e2c;         // +0xe2c; the heading CAnimatedPlayer::PostUpdate takes while melee immune.
    float fov;               // +0xe30; set by BIFunc_SetGameFOV.
    float targetFov;         // +0xe34; the clamped value SetZoom passes to TransitionFOV.
    float fovTarget;         // +0xe38; set by TransitionFOV.
    float fovRate;           // +0xe3c
    int fovMode;             // +0xe40
    CSprite *flashSprite;    // +0xe44; MuzzleFlash.gsh, allocated by Init.
    CSprite *binocularOverlay; // +0xe48; set by BIFunc_UseBinoculars.
    float recoilYaw;         // +0xe4c; accumulated by FireMyWeapon.
    float recoilPitch;       // +0xe50
    float peekYaw;           // +0xe54; the yaw kept by PeekLeftRight.
    float field_e58;         // +0xe58
    float field_e5c;         // +0xe5c
#ifdef _STLP_MAP
    typedef _STL::map<int, CPlayerWeaponObject *> WeaponMap;
#else
    struct WeaponMap { unsigned char storage[0x10]; }; // Fragments that do not read <map> first see its bytes.
#endif
    WeaponMap weaponMap;     // +0xe60; keyed by the weapon's name CRC.
    CPlayerWeaponObject *currentWeapon; // +0xe70
    CPlayerWeaponObject *weaponList; // +0xe74; the first of a ring linked through CPlayerWeaponObject::next.
    CWeapon *thrownWeapon; // +0xe78; checked by BIFunc_PlayerWeaponInfo when no weapon object matches.
    CHierObject *mmgHierarchy; // +0xe7c
    CStaticObject *mmgBase; // +0xe80; set by BIFunc_AttachHierBaseToMMG.
    MountedGunView *mountedGun; // +0xe84; SetZoom reads its zoom limit.
    int field_e88;           // +0xe88
    int field_e8c;           // +0xe8c
    int field_e90;           // +0xe90
    CWeapon *turretWeapon;   // +0xe94; SetDetonationTimeForPlayerTurret writes through it.
    CWeapon *mountedWeapon;  // +0xe98; used while pathBits bit 15 is set.
    unsigned char unknown_e9c[0xea0 - 0xe9c];
    Matrix mountedOffset;   // +0xea0; the gun's mount transform, replaced by mountedOffsetAlt while bits 18 and 17 are set.
    Matrix mountedPlayerOffset; // +0xee0; applied to the player's transform by SetPlayersMountedMGPositions.
    Matrix mountedSaved; // +0xf20
    Matrix mountedOffsetAlt; // +0xf60
    EClsnId mmgSavedId; // +0xfa0
    float mmgTurnScale;
    short mmgSavedRate, mmgSavedBullet;
    WeaponProperties *mmgSavedProperties;
    unsigned char unknown_fb0[0xfc0 - 0xfb0];
    EClsnId collisionId;     // +0xfc0
    int field_fc4;
    int mmgMuzzleParticle;
    unsigned char unknown_fcc[0xfe0 - 0xfcc];
    CVector3 mmgMuzzleScale, mmgDirection; // +0xfe0, +0xff0
    int field_1000;          // +0x1000
    CSprite *mountedCrosshair; // +0x1004; points at shared sprite storage.
    unsigned char unknown_1008[0x1010 - 0x1008];
    Matrix mmgShellOffset; // +0x1010
    Matrix viewProjection; // +0x1050; saved for the owning multiplayer view.
    BSObject *lookatTrigger; // +0x1090; set by HandleLookatTrigger, as the next two.
    float lookatAngle;       // +0x1094; radians, from the trigger's degrees.
    float lookatValue;       // +0x1098
    unsigned char unknown_109c[0x10a0 - 0x109c];
    CVector3 field_10a0;     // +0x10a0
    float field_10b0, field_10b4; // Yaw and pitch offsets in AttemptUpdate.
    float field_10b8;
    int cameraPitchUnhinged; // +0x10bc
    short surfaceSound; // +0x10c0; name from Frontline.
    short field_10c2;        // +0x10c2
    float field_10c4;        // +0x10c4
    float field_10c8;        // +0x10c8; the height OnCollision passes to UpdateHeight.
    float field_10cc;        // +0x10cc
    int field_10d0;          // +0x10d0
    char mountedShotSide;    // +0x10d4; PostUpdate alternates its low bits while bit 18 of the flags is set.
    unsigned char unknown_10d5[0x10d8 - 0x10d5];
    union {
        int viewWord;        // +0x10d8; compared with the draw binding's owner by CPlayerWeaponObject::Draw.
        struct {
            short viewWordHigh; // The word here compares to a draw view's owner in CAnimatedPlayer::Draw.
            short promptSlot;   // +0x10da; prompt buffer used by BIFunc_AddPlayerAmmo.
        };
    };
    int playerIndex;         // +0x10dc; read as a word and as its low byte.
    BSGO_Player scriptObject; // +0x10e0
    int field_112c;          // +0x112c
    float field_1130, field_1134, field_1138, field_113c; // +0x1130
    int field_1140;          // +0x1140
    CAnimatedPlayer *body;   // +0x1144; the multiplayer body, returned by BIFunc_MPGetPlayerBody.
    unsigned char unknown_1148[0x1150 - 0x1148];
    CCamera camera;          // +0x1150
    CCamera *GetCamera() { return &camera; } // Inferred: some callers go through the table, which a direct member call does not.
    CHeadsUpDisplay hud;     // +0x1410
    unsigned char unknown_1c64[0x1c70 - 0x1c64];
    short field_1c70;
    char name[0x1c80 - 0x1c72]; // +0x1c72; returned by GetName.
    union {
        int teamWord;        // +0x1c80; written whole by InitMultiplayer.
        struct {
            unsigned char unknown_1c80[3];
            unsigned char team; // +0x1c83
        };
    };
    int field_1c84;
    int fireDelay;           // +0x1c88; set from RESPAWN_FIRE_DELAY. Name from Frontline.
    union {
        float mountedHeading; // +0x1c8c; GetHeading's answer while bit 29 of the flags is set.
        float deathYaw;       // The yaw when the death sequence started (same word).
    };
    float deathPitch;        // +0x1c90
    unsigned char unknown_1c94[0x1ca0 - 0x1c94];
    AimAdjust aimAdjust;     // +0x1ca0
    LookAtTarget lookAt;     // +0x1cf0
    TargetFind targetFind;   // +0x1d30
    int field_1f10;          // +0x1f10; -1 from Init. src/bpd/propdat.cpp reads it too.
    unsigned char unknown_1f14[0x1f20 - 0x1f14]; // The allocations are this long.
};
#ifndef GAME_CAMERA_SHAKE_DESTRUCTOR // The kept weak copy's unit defines it out of line.
inline CPlayerObject::CCameraShake::~CCameraShake() {}
#endif
typedef char PlayerTargetFindSizeCheck[sizeof(CPlayerObject::TargetFind) == 0x1e0 ? 1 : -1];
typedef char PlayerObjectSizeCheck[sizeof(CPlayerObject) == 0x1f20 ? 1 : -1];

extern CPlayerObject *g_pPlayers[4];
#endif
