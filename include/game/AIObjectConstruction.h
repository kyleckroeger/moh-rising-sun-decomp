// AI-assisted GR8E69 lifetime views. See docs/Behaviors.md.
// Class names come from symbols. Data names and opaque extents describe
// the subobjects reached here. See AITargeting.h for ordinary member access.
#ifndef GAME_AI_OBJECT_CONSTRUCTION_H
#define GAME_AI_OBJECT_CONSTRUCTION_H
#pragma interface
#include "AIModuleConstruction.h"

class CAIStatus {
  public:
    CAIStatus();
    ~CAIStatus();
    int values[12];
};

class CAITarget {
  public:
    CAITarget();
    int nonAI;
    CAIObject *aiObject;
    BSObject *scriptObject;
};

class CAIFilterObject {
  public:
    void *gameObject;
    CAIObject *object;
    BSObject *scriptObject;
};

// Behavior's virtual slots through ReleaseResources, in original order.
class CBehavior {
  public:
    CAIObject *aiObject;
    int framesSinceUpdate, enabled;
    CBehavior();
    virtual ~CBehavior();
    virtual float GetCurrentHeuristicScore();
    virtual int GetHeuristicUpdateFrequency();
    virtual int UpdateHeuristicScore();
    virtual int StartBehavior();
    virtual void StopBehavior(bool);
    virtual void ReleaseResources();
    void SetOwner(CAIObject *owner) { aiObject = owner; }
};

struct aistatus_match {
    int var, value, comparison;
};

class CAIObject {
  public:
    CAIObject(BSObject *);
    virtual ~CAIObject();
    void RemoveFromGlobalList();
    CAIObject *nextGlobal;
    CAIFilterObject *filter;
    ISceneNode *sceneNode;
    BSObject *scriptObject;
    int highLevelState;
    unsigned char unknown_14[12];
    CAIPhysics physics;
    CAITargeting targeting;
    CAILocomotion locomotion;
    CAIAreaPathFinding areaPathFinding;
    CAISplinePathModule splinePath;
    CAIActivityZone activityZone;
    CBehavior *previousBehavior;
    BSObject *previousBehaviorScript;
    CBehavior *currentBehavior, *nextBehavior;
    CBehavior *state1[32];
    int state1Count;
    CBehavior *state2[32];
    int state2Count;
    CBehavior *state3[32];
    int state3Count;
    CBehavior *state4[32];
    int state4Count;
    float lastUpdateTime;
    unsigned char unknown_594[12];
    struct ZeroVector : public CVector3 {
        ZeroVector() { Set(0.0f, 0.0f, 0.0f); }
    };
    ZeroVector field_5a0, field_5b0;
    CVector3 field_5c0, field_5d0;
    unsigned int statusFlags2, previousStatusFlags2, statusFlags;
    CAIStatus status;
    int targeterCount;
    CAIObjectParameters parameters;
    int field_63c;
    CAITarget visionTarget, fieldOfViewTarget;
    unsigned char unknown_658[8];
    CVector3 field_660, field_670, field_680;
    unsigned char unknown_690[8];
    float fieldOfViewListRange, fieldOfViewObjectRange, fieldOfViewCorpseRange;
    float fieldOfViewObjectAngle, fieldOfViewListAngle, fieldOfViewCorpseAngle;
    aistatus_match visionMatchList[4];
    int visionMatchCount, inShadow;
    float shadowAmount;
    struct MatchList {
        aistatus_match *entries[4];
        aistatus_match storage[4];
        MatchList() {
            entries[0] = &storage[0];
            entries[1] = &storage[1];
            entries[2] = &storage[2];
            entries[3] = &storage[3];
        }
    } matches;
};

class CAIPlayerObject : public CAIObject {
  public:
    CAIPlayerObject(void *);
    virtual ~CAIPlayerObject();
    float health, maxHealth;
    ISceneNode *playerNode;
    float nextFieldOfViewCheck;
};

class CAITankObject : public CAIObject {
  public:
    CAITankObject(void *);
    virtual ~CAITankObject();
    void operator delete(void *);
    float health, maxHealth;
    aistatus_match targetMatchList[4];
    int targetMatchCount;
    unsigned char unknown_76c[4];
    CVector3 points[3];
    ISceneNode *tankNode;
    unsigned char unknown_7a4[12];
};

typedef char AIObjectSizeCheck[sizeof(CAIObject) == 0x730 ? 1 : -1];
typedef char AITankSizeCheck[sizeof(CAITankObject) == 1968 ? 1 : -1];
#endif
