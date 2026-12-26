// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#ifndef GAME_CAISOLDIER_OBJECT_H
#define GAME_CAISOLDIER_OBJECT_H
#pragma interface
#include "CAIObject.h"
#include "CAISnap.h"
#include "CAITactics.h"
#include "CAIThreatEvaluation.h"
#include "CBuddyFollowBehavior.h"
#include "CBuddyLeadBehavior.h"
#include "CCoverpointBehavior.h"
#include "CGrenadeResponseBehavior.h"
#include "CMountedMachineGunBehavior.h"
#include "CNullWeaponBehavior.h"
#include "CPistolBehavior.h"
#include "CPolemineBehavior.h"
#include "CRifleBehavior.h"
#include "CScriptedBehavior.h"
#include "CSwordBehavior.h"
class CSoldierObject;

class CAISoldierObject : public CAIObject {
  public:
    CAISoldierObject(void *);
    virtual ~CAISoldierObject();
    void *operator new(unsigned int, void *);
    void operator delete(void *);
    void Init();
    void SetSoldierObject(CSoldierObject *);
    virtual int ChooseTarget(float);
    virtual void PreUpdate();
    virtual void UpdateFromGameObject(IMovingSceneNode *);
    virtual void Update(float);
    virtual float GetAIValueByName(const char *);
    void SetInitialStatus();
    void UpdateStatus();
    virtual void SetupTargetMatchList(aistatus_match *, int);
    virtual ISceneNode *GetSceneNode();
    virtual void GetLookDirection(CVector3 &, CVector3 &);
    virtual int IsObjectInLineOfSight(const CVector3 &, float, bool, const CAITarget *);
    void OverrideLOSPosition(const CVector3 &);
    void StopOverrideLOSPosition();
    virtual void OnStateChange(EAIHighLevelState, EAIHighLevelState);
    virtual void OnDeath();
    virtual CAISoldierObject *AsAISoldierObject();
    float health;                         // +0x730
    float maxHealth;                      // +0x734
    aistatus_match targetMatchList[4];    // +0x738
    int targetMatchCount;                 // +0x768
    CSoldierObject *soldierObject;        // +0x76c
    CAISnap snap;                         // +0x770
    CAITactics tactics;                   // +0x7a0
    CAIThreatEvaluation threatEvaluation; // +0x7b0
    CMountedMachineGunBehavior mountedGun; // +0xb90
    CSwordBehavior sword;
    CPistolBehavior pistol;
    CRifleBehavior rifle;
    CNullWeaponBehavior unarmed;
    CBuddyLeadBehavior lead;
    CBuddyFollowBehavior follow;
    CScriptedBehavior scripted;
    CCoverpointBehavior cover;            // +0xd10
    CGrenadeResponseBehavior grenade;
    CPolemineBehavior polemine;
    int losOverride;                      // +0xdb8
    unsigned char unknowndbc[4];
    CVector3 losOverridePosition;         // +0xdc0
};

typedef char AISoldierSizeCheck[sizeof(CAISoldierObject) == 3536 ? 1 : -1];

#endif
