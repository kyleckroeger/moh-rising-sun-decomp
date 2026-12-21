// AI-assisted GR8E69 soldier module and behavior lifetimes. See docs/Behaviors.md.
// Prefix sizes follow the member constructor addresses in CAISoldierObject.
#ifndef GAME_AI_SOLDIER_CONSTRUCTION_H
#define GAME_AI_SOLDIER_CONSTRUCTION_H
#pragma interface
#include "AIObjectConstruction.h"

class CMountedMachineGunBehavior : public CBehavior {
  public:
    CMountedMachineGunBehavior();
    virtual ~CMountedMachineGunBehavior();
    unsigned char storage[72 - sizeof(CBehavior)];
};

class CSwordBehavior : public CBehavior {
  public:
    CSwordBehavior();
    virtual ~CSwordBehavior();
    unsigned char storage[28 - sizeof(CBehavior)];
};

class CPistolBehavior : public CBehavior {
  public:
    CPistolBehavior();
    virtual ~CPistolBehavior();
    unsigned char storage[28 - sizeof(CBehavior)];
};

class CRifleBehavior : public CBehavior {
  public:
    CRifleBehavior();
    virtual ~CRifleBehavior();
    unsigned char storage[28 - sizeof(CBehavior)];
};

class CNullWeaponBehavior : public CBehavior {
  public:
    CNullWeaponBehavior();
    virtual ~CNullWeaponBehavior();
    unsigned char storage[28 - sizeof(CBehavior)];
};

class CBuddyLeadBehavior : public CBehavior {
  public:
    CBuddyLeadBehavior();
    virtual ~CBuddyLeadBehavior();
    unsigned char storage[32 - sizeof(CBehavior)];
};

class CBuddyFollowBehavior : public CBehavior {
  public:
    CBuddyFollowBehavior(CAIActivityZone *);
    virtual ~CBuddyFollowBehavior();
    unsigned char storage[72 - sizeof(CBehavior)];
};

class CScriptedBehavior : public CBehavior {
  public:
    CScriptedBehavior();
    virtual ~CScriptedBehavior();
    unsigned char storage[96 - sizeof(CBehavior)];
};

class CCoverpointBehavior : public CBehavior {
  public:
    CCoverpointBehavior();
    virtual ~CCoverpointBehavior();
    unsigned char storage[96 - sizeof(CBehavior)];
};

class CGrenadeResponseBehavior : public CBehavior {
  public:
    CGrenadeResponseBehavior();
    virtual ~CGrenadeResponseBehavior();
    unsigned char storage[48 - sizeof(CBehavior)];
};

class CPolemineBehavior : public CBehavior {
  public:
    CPolemineBehavior();
    virtual ~CPolemineBehavior();
    unsigned char storage[24 - sizeof(CBehavior)];
};

class CAISoldierObject : public CAIObject {
  public:
    CAISoldierObject(void *);
    virtual ~CAISoldierObject();
    void operator delete(void *);
    float health, maxHealth;
    aistatus_match targetMatchList[4];
    int targetMatchCount;
    CSoldierObject *soldier;
    CAISnap snap;
    CAITactics tactics;
    CAIThreatEvaluation threatEvaluation;
    CMountedMachineGunBehavior mountedGun;
    CSwordBehavior sword;
    CPistolBehavior pistol;
    CRifleBehavior rifle;
    CNullWeaponBehavior unarmed;
    CBuddyLeadBehavior lead;
    CBuddyFollowBehavior follow;
    CScriptedBehavior scripted;
    CCoverpointBehavior cover;
    CGrenadeResponseBehavior grenade;
    CPolemineBehavior polemine;
    int losOverride;
    unsigned char unknown_dbc[4];
    CVector3 losOverridePosition;
};

typedef char AISoldierSizeCheck[sizeof(CAISoldierObject) == 3536 ? 1 : -1];
#endif
