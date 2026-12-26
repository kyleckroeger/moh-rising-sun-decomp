// AI-assisted reconstruction from GR8E69. Member views of the multiplayer bot classes:
// method and class names come from the symbol table, member names and offsets from
// their use in the reconstructed functions. This is not a complete class layout; see
// docs/Behaviors.md.
#ifndef GAME_AI_BOT_H
#define GAME_AI_BOT_H
#include "AITargeting.h"
#include "CMatrix.h"
#include "SceneNode.h"
class IVolume;
class CBullet;
class CCollision;
class CWeapon;
class CAreaPathNode;
// The state indices follow InitStates. Member names are inferred from the handlers.
enum eBotState {
    BotStateDead = 0, BotStateGoto, BotStateCombat, BotStateRetreat, BotStateChase,
    BotStateUseMMG, BotStateCamp, BotStateRecover
};
enum eBotMoveState { BotMoveUnknown = 0 };
// The lookup reads input/output pairs at an eight-byte stride.
struct SGraphPair {
    float x, y;
};
class CGraph {
  public:
    CGraph();
    float GetValue(float);
    void Set(SGraphPair *, unsigned int);
    SGraphPair *points;
    unsigned int count;
};
// Embedded in the bot at +0x1ac0, with its size up to the grenade pointer; the skills are read
// by the bot's decisions, and their meanings are not established.
class CBotCharacter {
  public:
    CBotCharacter();
    void Init();
    float attributes[7];   // +0x00; all set to one value by Init.
    float aimSkill; // +0x1c
    float skills[7];       // +0x20
    float field3c; // Set to 1.0 when the bot is created.
    float burstSkill;      // +0x40, used to calculate burst duration and pause.
    float field44; // Used in strafe timing and grenade awareness.
    float field48;         // +0x48
    int field4c;           // +0x4c
    int field50;           // +0x50
    float field54;         // +0x54
    float field58;         // +0x58
};
// One entry of the bot's weapon table (40 bytes, from +0x1a20); the field names are inferred.
class CBotWeapon {
  public:
    float GetIdealRange(CBotCharacter *);
    float RateWeapon(CWeapon *, float);
    void Init(CWeapon *, CBotCharacter *);
    float rating;      // +0x00; compared by ChooseWeapon and RetreatForAmmo.
    float ammoRating;  // +0x04
    CGraph distanceGraph; // +0x08
    CGraph ammoGraph;     // +0x10
    CGraph rangeGraph;    // +0x18, supplies minimum, maximum and ideal range
    float preference;     // +0x20
    int weapon;        // +0x24, possession flag. AddWeaponSet writes zero or one.
};
// Candidate cover positions and the choice among them; the tag comes from FindCover2's symbol, the members are inferred.
class CAreaEdge;
struct sCoverData {
    CVector3 positions[5];     // +0x00
    unsigned short pathNode;   // +0x50
    int index;                 // +0x54
    int coverPending;          // +0x58, set by the chase state.
    float lengthSquared;       // +0x5c
    char crouchHabit;          // +0x60, 1 forces crouching when the bot reaches cover.
    short pathStep;            // +0x62, -1 on reset and tested for shared cover.
    CAreaEdge *edge;           // +0x64
    unsigned int field68, field6c; // +0x68 and +0x6c, copied as words.
};
typedef char CoverDataSizeCheck[sizeof(sCoverData) == 112 ? 1 : -1];
// One tracked enemy (eighty bytes, from the array stride).
struct EnemyInfo {
    bool inView;        // +0x00; tested by EnemyInView.
    unsigned char unknown04[0x10 - 4];
    CVector3 position;  // +0x10
    CVector3 displacement; // +0x20
    float lastSeenTime; // +0x30
    float lastMovedTime;
    CAIObject *ai;      // +0x38
    float distance;     // +0x3c
    float score;       // +0x40
    unsigned char unknown44[4];
    float damage;      // +0x48
    unsigned char unknown4c[4];
};
typedef char EnemyInfoStrideCheck[sizeof(EnemyInfo) == 80 ? 1 : -1];
class CBotObject;
class TriggerObject;
class MMG_Info {
  public:
    int IsInUse();
    void SetInUse(bool);
    void *gun;              // +0x00
    TriggerObject *trigger; // +0x04
    int field08; // Word cleared at setup, precise type unknown.
    float angleZ, angleY, horizontalLimit, verticalLimit;
    unsigned char unknown1c[4];
    CVector3 firstAxis;     // +0x20; the score needs the enemy on the positive side of both axes.
    CVector3 secondAxis;    // +0x30
    CVector3 position;      // +0x40
};
// A camping point's look target (32 bytes, from the array stride). The fourth word of the position
// scales the look time in SetCampingLookat.
struct CampingLookat {
    CVector3 position;
    unsigned char group;
    unsigned char unknown11[15];
};
// One camping point (48 bytes, from the array stride).
class CampingPoint {
  public:
    CVector3 *GetLookat(unsigned char);
    CVector3 position;
    unsigned char group;                    // +0x10; the point a bot just left rules out its group.
    unsigned char type;                     // +0x11; 0 and 2 decide the crouch in BS_Enter_Camp.
    unsigned char lookatCount;              // +0x12
    unsigned char unknown13[0x16 - 0x13];
    unsigned char lookatIndices[0x20 - 0x16]; // +0x16, indexed by GetLookat
    float range; // +0x20, used by RateWeapons
    unsigned char unknown24[12];
};
class CBotMan {
  public:
    CBotMan();
    void SetupCampingPoints();
    void SetupMMG(int, CStaticObject *, BSObject *);
    int InitBotAttributes();
    CVector3 CalcTeamCentre(int);
    void Init();
    void Update(float);
    int FindCampingPoint(CBotObject *);
    int CampingPointInUseByTeammate(CBotObject *, int);
    float FindClosestHealthPack(CBotObject *, CVector3 &);
    float CalcMMGScore(CBotObject *, unsigned long, CVector3 &);
    int FindMMG(CBotObject *);
    MMG_Info *GetMMG(int index) { return &mmgs[index]; }
    CAIObject *enemies[8];            // +0x000; eight indices used by UpdateEnemyInfo.
    unsigned char unknown020[0x40 - 0x20];
    CBotObject *bots[8];               // +0x40; eight entries cleared by Init.
    MMG_Info mmgs[8];                  // +0x60; eight entries cleared by Init.
    CampingPoint campingPoints[32];  // +0x2e0
    CampingLookat lookats[64];         // +0x8e0
    // Two further 32-entry arrays have the same stride and vector prefix.
    struct VectorEntry {
        CVector3 position;
        unsigned char unknown10[16];
    };
    VectorEntry entries10e0[32];
    VectorEntry entries14e0[32];
    unsigned int lookatCount;         // +0x18e0
    unsigned int campingPointCount;    // +0x18e4
    unsigned char unknown18e8[0x18f0 - 0x18e8];
    unsigned int mmgCount;             // +0x18f0
    int enemyCount;                    // +0x18f4
    unsigned char unknown18f8[0x1a2c - 0x18f8];
    float clock;                       // +0x1a2c
    int resetFlag;                     // +0x1a30; cleared by BotSetup.
};
extern CBotMan g_BotMan;
// The bot derives from the soldier object. The IDestructible prefix supplies
// the primary virtual dispatch table used by the state member pointers.
class CBotObject : public IDestructible {
  public:
    virtual ~CBotObject();
    float GetClock();
    CAIObject *GetEnemyAI(unsigned int);
    struct EnemyInfo &GetEnemyInfo(unsigned int);
    struct EnemyInfo *GetpEnemyInfo(unsigned int);
    void UpdateEnemyInfo(float);
    int IsObjectInBotFieldOfView(const CVector3 &, float, float, bool, bool);
    CBotObject *AsBotObject();
    const CBotObject *AsBotObject() const;
    int EnemyInView();
    float GetHealth();
    char *GetName();
    unsigned char GetPlayerIndex();
    unsigned char GetTeam();
    float GetHealthPercent();
    void SetLookTarget(const CVector3 &);
    void SetMoveTarget(const CVector3 &);
    void LookAlongPath();
    int FollowingAStar();
    void StopAStar();
    int WithinGrenadeBlastRadius();
    void *GetCurrentPathNode();
    CampingPoint *GetCurrentCampingPoint();
    void SetPlayerIndex(unsigned char);
    void SetName(const char *);
    int CanFireWeapon();
    void StartReload();
    void FireAtEnemy();
    void Jump();
    void *GetGrenade();
    float GetMinWeaponRange();
    float GetMaxWeaponRange();
    IVolume *GetLocalBoundingVolume(ISceneNode::EVolumeType) const;
    IVolume *GetWorldBoundingVolume(ISceneNode::EVolumeType) const;
    float GetValue(const char *);
    void HandleEvent(unsigned short, void *);
    void ClearEvents();
    int BelowAStarCheck();
    void UpdateTargetting();
    void CheckTrigger();
    void InitStates();
    void ProcessState();
    void StealthLook();
    void Init();
    void InitAI();
    void UpdateAI(float);
    void PathUpdate();
    void GrenadeCheck();
    void ShootEnemy();
    int TeammateInLOF(bool);
    void BotFireCurrentWeapon();
    int BotFireWeapon(int, CVector3 &, CVector3 &);
    int DirectPathOK(const CVector3 &);
    void AStarAvoid(CVector3 &);
    int AvoidGrenade(CVector3 &);
    void CalcMove(float);
    void BS_Enter_Dead();
    int BS_Dead();
    void BS_Enter_Goto();
    int BS_Goto();
    void BS_Enter_Combat();
    int BS_Combat();
    void SetStrafeTarget();
    void StrafeEnemy();
    int MoveToPeekPosition();
    void UpdateCoverMovement();
    int CoverPointHasVisibility(const CVector3 &);
    void ThrowGrenade();
    void ThrowGrenade(const CVector3 &);
    void BeginUpdate(float);
    void AttemptUpdate(float);
    int CanThrowGrenade();
    int AssistTeammate();
    int FollowTeammate();
    int GoalReached();
    CVector3 GetFollowTeammatePos();
    void CheckForNearbyPowerups();
    void BS_Enter_Retreat();
    int BS_Retreat();
    void BS_Enter_Chase();
    int BS_Chase();
    void BS_Enter_UseMMG();
    int BS_UseMMG();
    void BS_Exit_UseMMG();
    void BS_Enter_Camp();
    void BS_Exit_Camp();
    int BS_Camp();
    void BS_Enter_Recover();
    int BS_Recover();
    void SetMoveState(eBotMoveState);
    int EnemyJustGoneOutOfSight();
    void SetNewObjectivePos();
    void ChangeState(eBotState, char *);
    int Respawn();
    void ClearBotData();
    void AddWeaponSet();
    void ResetWeaponSet();
    void HitPickup(CStaticObject *);
    void HandleBulletCollision(CBullet *, const CCollision &);
    void OnCollision(const CCollision &);
    void DropMPDumpObject();
    int FindWeapon(CVector3 *where, CWeapon *weapon);
    int FindHealth(CVector3 *where);
    int FindAmmo(CVector3 *where);
    int RetreatForHealth();
    int RetreatForAmmo();
    int RetreatForWeapons();
    int CalcAStarPath(const CVector3 &, CAreaPathNode *);
    void SetCampingLookat();
    CVector3 EstimateEnemyPosition();
    int WantToRetreat();
    int BoredOfWaiting();
    int UpdateThreatDirections();
    int IsPointVisible(CVector3 *, CVector3 *);
    int AddHealth(int);
    void AddAmmo(CWeapon *, int);
    void TeamAdjustDistance(float &, CVector3 &);
    void ChooseWeapon();
    void UpdateLookDir();
    int WantToStrafe();
    int DirectChase(CVector3 &);
    int ChaseDecision(bool);
    int CoverPointChase(CVector3 &, float, float);
    void RateWeapons();
    void ChangeWeapon(int);
    unsigned char unknown0004[0xd0 - 0x4];
    CMatrix matrix; // +0xd0; the first argument of CreateDumpObject
    IVolume *localVolumeType3;
    IVolume *localVolumeType0;
    IVolume *worldVolumeType3;
    IVolume *worldVolumeType0;
    BSObject *scriptObject; // +0x120
    unsigned char unknown0124[0x190 - 0x124];
    CVector3 position; // +0x190, Respawn and BS_Dead
    unsigned char unknown01a0[0xf20 - 0x1a0];
    int currentWeaponIndex; // +0xf20
    unsigned char unknown0f24[0x1010 - 0xf24];
    unsigned char localVolumeType2[0x20]; // +0x1010, returned by address
    unsigned char worldVolumeType2[0x15a8 - 0x1030]; // +0x1030, extent unknown
    CAIObject *aiObject; // +0x15a8
    unsigned char unknown15ac[0x1610 - 0x15ac];
    typedef int (CBotObject::*StateUpdate)();
    typedef void (CBotObject::*StateHook)();
    StateUpdate stateUpdates[8]; // +0x1610
    StateHook stateEntries[8]; // +0x1650
    StateHook stateExits[8]; // +0x1690
    int eventCount; // +0x16d0
    int eventIndex; // +0x16d4
    unsigned char unknown16d8[8];
    CVector3 soundOffset; // +0x16e0
    CVector3 soundPosition; // +0x16f0; looked at while a sound is recent
    float soundTime; // +0x1700
    unsigned char unknown1704[12];
    unsigned char localVolumeType1[0x40]; // +0x1710
    unsigned char worldVolumeType1[0x40]; // +0x1750
    EnemyInfo enemyInfo[8]; // +0x1790, eight records visited by UpdateEnemyInfo.
    EnemyInfo *enemyInView; // +0x1a10; null when no enemy is tracked
    EnemyInfo *previousEnemy;
    int botId; // +0x1a18; printed by the combat state
    int characterIndex; // +0x1a1c, loaded from bot data after the initial slot index.
    CBotWeapon weapons[4]; // +0x1a20; four entries, from the loops over them
    CBotCharacter character; // +0x1ac0
    void *grenade; // +0x1b1c
    int bestWeaponIndex; // +0x1b20; compared with the current weapon by ChooseWeapon
    int fireBlockState; // +0x1b24; 5 stops CanFireWeapon
    int moveState; // +0x1b28; written by SetMoveState
    int objectiveType; // +0x1b2c
    CVector3 lookDirection; // +0x1b30, replaces the result of GetLookDirection
    CVector3 lookTarget; // +0x1b40
    CVector3 moveTarget; // +0x1b50
    CVector3 field1b60;
    sCoverData cover;   // +0x1b70; filled by FindCover2.
    CVector3 threatPositions[5]; // +0x1be0; read by UpdateLookDir; extent from the count at +0x1c30
    int threatCount; // +0x1c30
    unsigned char unknown1c34[0x1c40 - 0x1c34];
    unsigned int moveType; // +0x1c40
    float combatTimer; // +0x1c44
    float field1c48;
    int visionIndex; // +0x1c4c
    float fireDelay; // +0x1c50
    float reloadEndTime; // +0x1c54
    float respawnTime; // +0x1c58
    float coverTimers[3]; // +0x1c5c; cleared when a chase goes to cover. Meaning inferred from that only.
    int fireAtEnemy; // +0x1c68
    int lookAlongPath; // +0x1c6c
    int jump; // +0x1c70
    int grenadePending; // +0x1c74
    int goalWalking; // +0x1c78, set when the target is within SpreadAngle.
    int mmgIndex; // +0x1c7c; -1 for none
    int wantAmmo; // +0x1c80
    int lowAmmoWeaponCRC; // +0x1c84
    int wantWeapon; // +0x1c88
    unsigned char unknown1c8c[0x1c90 - 0x1c8c];
    int wantHealth; // +0x1c90
    float lastObjectiveDistance; // +0x1c94
    unsigned char unknown1c98[8];
    CVector3 grenadePosition; // +0x1ca0
    float grenadeDistanceSquared; // +0x1cb0
    int avoidingGrenade; // +0x1cb4
    int avoidanceSide; // +0x1cb8, set to 1 or -1 by AStarAvoid
    unsigned char unknown1cbc[0x1cd0 - 0x1cbc];
    int stationaryGrenade; // +0x1cd0, set when grenade speed is below the threshold.
    float campStartTime; // +0x1cd4
    float nextLookTime; // +0x1cd8
    int campingLookat; // +0x1cdc
    int currentCampingPoint; // +0x1ce0
    int crouching; // +0x1ce4; cleared with move state 2 and by BS_Exit_Camp
    int combatMode; // +0x1ce8; 8 on entering combat
    int combatPeekMode; // +0x1cec
    float reactionTime; // +0x1cf0; multiplies the damage chase factor
    int thinkCountdown; // +0x1cf4
    unsigned char unknown1cf8[8];
    unsigned char splineStorage[0x1e30 - 0x1d00]; // +0x1d00, passed to area pathfinding.
    unsigned int stuckFrames;
    int enemyOutOfSightFrames; // +0x1e34; compared with OUT_OF_SIGHT_DELAY
    CBotObject *followTarget; // +0x1e38; watched while following
    unsigned char unknown1e3c[0x1e40 - 0x1e3c];
    CVector3 teamCentre; // +0x1e40
    float boredDelay; // +0x1e50
    unsigned char unknown1e54[0x1e60 - 0x1e54];
    CVector3 retreatFrom; // +0x1e60
    float field1e70, field1e74;
    int forceCoverMove; // +0x1e78
    CGraph aimResponse; // +0x1e7c
    float aimOffset;     // +0x1e84
    float aimStart;      // +0x1e88
    float lookTargetExpireTime; // +0x1e8c
    float field1e90; // Burst deadline shared by ShootEnemy and BotFireWeapon.
    unsigned char playerIndex; // +0x1e94
    char name[1]; // +0x1e95; extent not established
    unsigned char unknown1e96[0x1ea0 - 0x1e96];
    float attributesA[4]; // +0x1ea0, paired stores in InitBotAttributes.
    float attributesB[4]; // +0x1eb0
    int field1ec0;
    int recoveryCountdown; // +0x1ec4
    CAIObject *collisionAI; // +0x1ec8, set with recoveryCountdown by OnCollision
    unsigned char unknown1ecc[4];
    CVector3 recoveryPosition; // +0x1ed0
    void *recoveryNode;
    int freeFrames;
    float field1ee8;
    float mmgTime; // +0x1eec
    int fireMMG; // +0x1ef0
    int highAngleGrenade; // +0x1ef4, set from height and elevation thresholds.
    float grenadeDelay; // +0x1ef8
    float grenadeShootValue; // +0x1efc, the first float passed to Shoot after the delay.
    int field1f00, field1f04; // Written by ClearBotData.
    unsigned char unknown1f08[8];
    CVector3 repeatStart; // +0x1f10
    CVector3 repeatGoal; // +0x1f20
    int repeatStartNode, repeatGoalNode; // +0x1f30, +0x1f34
    int repeatHasGoalNode; // +0x1f38
};
#endif
