// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// The base of the AI objects. Its table pointer follows its data, at +0x72c.
#ifndef GAME_CAIOBJECT_H
#define GAME_CAIOBJECT_H
#include "CAIActivityZone.h"
#include "CAIAreaPathFinding.h"
#include "CAIFilterObject.h"
#include "CAILocomotion.h"
#include "CAIPhysics.h"
#include "CAISplinePathModule.h"
#include "CAIStatus.h"
#include "CAITargeting.h"
#include "CBehavior.h"
class CAISoldierObject;
class CAITankObject;
class IMovingSceneNode;

namespace AI {
void Log(CAIObject *, char *, ...);
}

class CAIObject {
  public:
    CAIObject(BSObject *);
    virtual ~CAIObject();
    virtual CAISoldierObject *AsAISoldierObject() { return 0; }
    virtual void *AsAIPlayerObject() { return 0; }
    virtual CAITankObject *AsAITankObject() { return 0; }
    virtual void PreUpdate();
    virtual void Update(float);
    virtual void UpdateFromGameObject(IMovingSceneNode *);
    virtual void OnStateChange(EAIHighLevelState, EAIHighLevelState) {}
    virtual void OnDeath() {}
    virtual void SetupTargetMatchList(aistatus_match *, int) {}
    virtual int ChooseTarget(float);
    virtual bool IsCrouching() const { return false; }
    virtual int IsPlayer() const { return 0; }
    virtual void GetLookDirection(CVector3 &, CVector3 &) = 0;
    virtual float GetAIValueByName(const char *);
    virtual int IsObjectInLineOfSight(const CVector3 &, float, bool, const CAITarget *);
    virtual ISceneNode *GetSceneNode() = 0;
    static CAIObject *GetGlobalListStart();
    void Init();
    void SetAIStatusVar(aistatus_var, int);
    int IsObjectInFieldOfView(CAIObject &, float, float);
    int IsObjectInFieldOfView(const CVector3 &, float, float, bool, ISceneNode *);
    int IsObjectInFieldOfView(const CVector3 &, const CVector3 &, const CVector3 &, float, float, bool, ISceneNode *);
    int IsObjectOccluded(const CVector3 &, const CVector3 &, bool, ISceneNode *);
    CAITarget *CheckFieldOfViewModeObject();
    int CheckFieldOfViewModeList(CAITarget &);
    int SearchNonAITargetsInFieldOfView(CAITarget &);
    int CheckFieldOfViewCorpse(CAITarget &);
    CAITarget *CheckLineOfSightModeObject();
    int CheckLineOfSightModeList(CAITarget &);
    int IsTargetInLineOfSight(float);
    int IsObjectInLineOfSight(const CVector3 &, const CVector3 &, float, bool) const;
    int IsObjectReachable(const CVector3 &);
    int IsObjectInLineOfSight(const CAITarget &, float);
    float GetHearingDistance();
    CBehavior *FindMatchingBehavior(EBehaviorType);
    CBehavior *FindMatchingBehaviorByCRC(int);
    float GetDistanceSquaredXYReal(CAITarget);
    // Original nested enum tag; its members are unknown.
    enum ECollisionTestStyle { CollisionTestStyleDefault = 0 };
    int ComputeStatusDistance(CAITarget *);
    int ComputeStatusExponentialDistance(CAITarget *);
    int ComputeStatusThreatValue(CAITarget *);
    int ComputeStatusLOSValue(CAITarget *);
    int ComputeStatusIsEnemy(CAITarget *);
    float PerformCollisionTest(ECollisionTestDirection, float, ECollisionTestStyle);
    void SetupFieldOfViewModeList(aistatus_match *, int, float, float);
    void SetupLineOfSightModeList(aistatus_match *, int, float);
    void SetupFieldOfViewModeObject(const CAITarget &, float, float);
    void SetupLineOfSightModeObject(const CAITarget &, float);
    void EnableBehavior(EBehaviorType);
    void DisableBehavior(EBehaviorType);
    int IsBehaviorEnabled(EBehaviorType);
    int ChooseBehavior();
    int ChooseNewBehavior();
    int StartBehavior();
    void StopBehavior(bool);
    void ClearBehavior();
    int GetBehaviorCapability(ECapability);
    CBehavior *FindBestBehavior();
    CBehavior *FindMatchingBehviorFromCurrentState(EBehaviorType);
    void GetLocation(float *, float *, float *);
    void GetLocation(CVector3 *);
    float GetDistanceXYZReal(CAIObject *);
    float GetDistanceXYReal(CAIObject *);
    int CheckIncomingFlagAll(unsigned int) const;
    int GetAIStatusVar(aistatus_var) const;
    void AddToGlobalList();
    void RemoveFromGlobalList();
    void RemovePointersTo(CAIObject *);
    int GetPreviousBehaviorType();
    int GetNextBehaviorType();
    BSObject *GetNextBehaviorScript();
    void SetHighLevelState(EAIHighLevelState);
    int IsNearbyPositionOnAStarMesh(ECollisionTestDirection, float);
    void SetupFieldOfViewCorpse(float, float);
    int FindRunAwayPoint(const ISceneNode *, float, CVector3 *, bool);
    static void ResetGlobalList();
    void UpdateHeuristics(int, bool);
    int IsValidTargetTeam(unsigned char);
    CAIObject *GetNextVisionTarget();
    int IsObjectInVisionDistance(const CVector3 &, float) const;
    CAIObject *nextGlobal;       // +0x00; the global AI object list.
    CAIFilterObject *filter;     // +0x04; the owning filter.
    ISceneNode *sceneNode;       // +0x08; set by UpdateFromGameObject.
    BSObject *scriptObject;
    EAIHighLevelState highLevelState; // +0x10
    unsigned char unknown14[12];
    CAIPhysics physics;                 // +0x20
    CAITargeting targeting;             // +0xa0
    CAILocomotion locomotion;           // +0x1b0
    CAIAreaPathFinding areaPathFinding; // +0x230
    CAISplinePathModule splinePath;     // +0x2f0
    CAIActivityZone activityZone;       // +0x340
    CBehavior *previousBehavior;        // +0x370
    BSObject *previousBehaviorScript;   // +0x374
    CBehavior *currentBehavior;         // +0x378
    CBehavior *nextBehavior;            // +0x37c
    // The behaviors to choose from in each high-level state.
    CBehavior *state1Behaviors[32]; // +0x380
    int state1Count;
    CBehavior *state2Behaviors[32]; // +0x404
    int state2Count;
    CBehavior *state3Behaviors[32]; // +0x488
    int state3Count;
    CBehavior *state4Behaviors[32]; // +0x50c
    int state4Count;
    float lastUpdateTime;     // +0x590; written from the AI clock by Update.
    int cookie;               // +0x594; script-owned value (BIFunc_GetCookie/SetCookie).
    unsigned char team;       // +0x598; set by BIFunc_AISetTeam.
    unsigned char unknown599; // +0x599; 4 for soldiers, 7 for tanks and 5 for players.
    short id;                 // +0x59a; the trigger's "ID".
    unsigned char unknown59c[4];
    // A vector its constructor clears.
    struct ZeroVector : public CVector3 {
        ZeroVector() { Set(0.0f, 0.0f, 0.0f); }
    };
    ZeroVector field5a0, field5b0;
    CVector3 field5c0, field5d0;
    unsigned int statusFlags2;         // +0x5e0; bit 0 cleared with flag 2.
    unsigned int previousStatusFlags2; // +0x5e4
    unsigned int statusFlags;          // +0x5e8; set and cleared by BIFunc_AISendFlag.
    CAIStatus status;                  // +0x5ec
    int targeterCount;                 // +0x61c; objects targeting this one, per CAITargeting::SetTarget.
    CAIObjectParameters parameters;    // +0x620
    int field63c;
    CAITarget visionTarget;      // +0x640; last match in field-of-view list mode.
    CAITarget fieldOfViewTarget; // +0x64c; field-of-view object mode.
    unsigned char unknown658[8];
    CVector3 field660, field670, field680;
    unsigned char unknown690[8];
    float fieldOfViewListRange;    // +0x698
    float fieldOfViewObjectRange;  // +0x69c
    float fieldOfViewCorpseRange;  // +0x6a0
    float fieldOfViewObjectAngle;  // +0x6a4; scaled from the caller's value.
    float fieldOfViewListAngle;    // +0x6a8
    float fieldOfViewCorpseAngle;  // +0x6ac
    aistatus_match visionMatchList[4]; // +0x6b0
    int visionMatchCount;              // +0x6e0
    int inShadow;                      // +0x6e4
    float shadowAmount;                // +0x6e8
    // Pointers to the four records that follow them; a built-in returns the address.
    struct MatchList {
        aistatus_match *entries[4];
        aistatus_match storage[4];
        MatchList() {
            entries[0] = &storage[0];
            entries[1] = &storage[1];
            entries[2] = &storage[2];
            entries[3] = &storage[3];
        }
    } matchList; // +0x6ec
};

static inline CAITargeting &GetTargeting(CAIObject *object) { return object->targeting; }

// Selects blind fire and the two accuracy angles/ranges for a script level. Not a member: AIObject.cpp would then have
// kept a copy.
static inline void SetAccuracy(CAIObject *object, int level) {
    GetTargeting(object).blindFireMode = level;
    switch (level) {
    case 0:
        object->parameters.accuracyNear = 3.0f * 0.017453294f;
        object->parameters.accuracyFar = 2.5f;
        break;
    case 1:
        object->parameters.accuracyNear = 2.0f * 0.017453294f;
        object->parameters.accuracyFar = 1.8f;
        break;
    case 2:
        object->parameters.accuracyNear = 0.017453294f;
        object->parameters.accuracyFar = 0.666f;
        break;
    }
}

typedef char AIObjectSizeCheck[sizeof(CAIObject) == 0x730 ? 1 : -1];

#endif
