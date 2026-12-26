// AI-assisted reconstruction from GR8E69. See docs/Targeting.md.
#ifndef GAME_CAITARGETING_H
#define GAME_CAITARGETING_H
#ifndef GAME_WHOLE_FILE
#pragma interface
#endif
#include "CAIModule.h"
#include "AIAim.h"
#include "CAITarget.h"
#include "LocationTargetInfo.h"
class CAIPhysics;
class ISceneNode;

// Original enum tag; numeric members are descriptive, not recovered names.
enum AIFILTER_WEAPON_AIM_MODE {
    WeaponAimModeUnset = 0, WeaponAimMode1 = 1, WeaponAimMode2 = 2,
    WeaponAimMode6 = 6, WeaponAimMode8 = 8
};

class CAITargeting : public CAIModule {
  public:
    CAITargeting(CAIPhysics *, CAIObjectParameters *, ISceneNode *);
    CAIPhysics *physics;
    CAIObjectParameters *parameters;
    ISceneNode *sceneNode;
    CAITarget target;
    unsigned char unknown1c[4];
    CVector3 lastSeenPosition;
    float lastSeenTime;
    int lastSeenSet, visionVisible;
    unsigned char unknown3c[4];
    CAILaggedVector targetMotion; // +0x40, scene query and lagged position
    unsigned char unknown68[8];
    CVector3 modifiedPosition;
    CAILaggedVector aimOffset; // +0x80
    unsigned char unknownA8[8];
    CVector3 positionOffsetMin; // +0xb0, random aim offset
    CAILaggedVector relativeMotion; // +0xc0
    unsigned char unknownE8[8];
    int aimDirty; // +0xf0; set when an aim modifier changes.
    int alerted; // +0xf4; set to 1 by BIFunc_AISendFlag flag 1.
    float targetUpdateTime; // +0xf8; written after the script-target update.
    int blindFireMode; // +0xfc; observed selectors 0, 1 and 2.
    int weapon; // +0x100; passed to AdjustAimPosition.
    AIFILTER_WEAPON_AIM_MODE aimMode; // +0x104.
    float inverseBulletSpeed; // +0x108; written by the soldier filter.
    unsigned char unknown10c[4];
    CAITarget GetTarget() const { return target; }
    void GetLastSeenTargetPosition(CVector3 &);
    void GetModifiedTargetPosition(CVector3 &);
    void SetLastSeenTargetPosition(const CVector3 &);
    int IsLastSeenTargetPositionSet();
    int CouldVisionSeeTarget();
    void Update();
    void UpdatePostionOffsetMin();
    void CalculateTargetPosition();
    bool UpdateReactionTime();
    void UpdateTargetPosition();
    void UpdateNonAITargetPosition();
    void SetNonAITarget(BSObject *);
    CAIObject *SetTarget(CAIObject *); // Returns the current target (its body loads it last).
    void AdjustAimPosition(CVector3 *, int, AIFILTER_WEAPON_AIM_MODE *);
    void AdjustForSniperAimMode(CVector3 *, AIFILTER_WEAPON_AIM_MODE);
    void AdjustForBazookaAimMode(CVector3 *, AIFILTER_WEAPON_AIM_MODE);
    void ChooseSniperAimMode(AIFILTER_WEAPON_AIM_MODE *);
    void ChooseBazookaAimMode(AIFILTER_WEAPON_AIM_MODE *);
    void GetAdjustedAimTargetPosition(CVector3 &);
    bool DoBlindFire();
    float GetDistanceToTargetSquaredXYZReal();
    BSObject *GetTargetScript() const;
    static void RegisterLocationTarget(int, bool, ETeam, BSObject *);
    static void DeRegisterLocationTarget(int);
    static void ResetLocationTargets();
    static _LocationTargetInfo GetLocationTarget(int);
    bool IsNonAITarget() const;
    bool HasValidTarget() const;
    float TestGrenadeShot(float);
    int ChooseGrenadeShot(int, float &); // Stand-in; see AITargeting.cpp.
    bool GetTargetGuessPosition(CVector3 &);
};

#endif
