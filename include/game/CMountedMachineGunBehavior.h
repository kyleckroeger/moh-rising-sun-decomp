// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// Walks to a mounted gun and uses it. Type 3.
#ifndef GAME_CMOUNTED_MACHINE_GUN_BEHAVIOR_H
#define GAME_CMOUNTED_MACHINE_GUN_BEHAVIOR_H
#include "CBehavior.h"
class CStaticObject;
class TriggerObject;

class CMountedMachineGunBehavior : public CBehavior {
  public:
    CMountedMachineGunBehavior();
    virtual ~CMountedMachineGunBehavior();
    virtual float GetCurrentHeuristicScore();
    virtual int GetHeuristicUpdateFrequency();
    virtual int UpdateHeuristicScore();
    virtual int StartBehavior();
    virtual void StopBehavior(bool);
    virtual void ReleaseResources();
    virtual int GetCapabilities(ECapability);
    virtual int GetType() { return 3; }
    virtual BSObject *GetScriptObject() { return gunScript; }
    void SetBehaviorStyle(EAIHighLevelState);
    int DoIOwnMMG(TriggerObject *);
    TriggerObject *ChooseMMGPoint();
    int ShouldILeaveMMG(CAIObject *);
    void Arrived();
    void CantReachMMG();
    void HitFromBehind();
    void ForceToMMG();
    void ForceToMMGFeeder();
    static void DeregisterGun(int);
    static int GetFeederByLinkCode(int);
    static CStaticObject *GetGunByLinkCode(int);
    static void RegisterFeeder(int, BSObject *);
    static void RegisterGun(int, CStaticObject *);
    static void DeregisterAllGuns();
    static void DeregisterAllFeeders();
    static void DeregisterMMGTriggers();
    static void RegisterMMGTriggers();
    EAIHighLevelState behaviorStyle; // +0x10; the name's event argument.
    float heuristicScore;            // +0x14
    BSObject *gunScript;             // +0x18
    int gunLink;                   // +0x1c, MMGLink from the chosen trigger.
    float maxHorizontalAngle;      // +0x20, in radians.
    TriggerObject *bidTrigger;       // +0x24; withdrawn by the destructor.
    int arrived;                     // +0x28
    int stopping;                    // +0x2c
    int forced;                      // +0x30
    int cantReach;                   // +0x34
    float retryTime;                 // +0x38; set by CantReachMMG and HitFromBehind.
    float field3c;                   // +0x3c
    int hitFromBehind;               // +0x40
    int field44;                     // +0x44
};

#endif
