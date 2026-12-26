// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// Chooses, walks to and holds a cover point. Type 4.
#ifndef GAME_CCOVERPOINT_BEHAVIOR_H
#define GAME_CCOVERPOINT_BEHAVIOR_H
#include "CBehavior.h"
#include "CVector3.h"
class CAISoldierObject;
class CCoverPoint;
class ISceneNode;
class TriggerObject;

// Original tag, meanings of the selectors are unresolved.
enum ECoverPointSelectionType { CoverSelection0, CoverSelection1, CoverSelection2,
    CoverSelection3, CoverSelection4, CoverSelection5, CoverSelection6 };
class CCoverpointBehavior : public CBehavior {
  public:
    CCoverpointBehavior();
    virtual ~CCoverpointBehavior();
    static void UpdateCoverpointsOutOfArea(const ISceneNode *);
    virtual float GetCurrentHeuristicScore();
    virtual int GetHeuristicUpdateFrequency();
    virtual int UpdateHeuristicScore();
    virtual int StartBehavior();
    virtual void StopBehavior(bool);
    virtual void ReleaseResources();
    virtual int GetCapabilities(ECapability);
    virtual int GetType() { return 4; }
    virtual BSObject *GetScriptObject() { return coverScript; }
    CCoverPoint *ChooseCoverpoint();
    CCoverPoint *ChooseCoverPoint(ECoverPointSelectionType, const ISceneNode *, float, float);
    void CheckCoverpointUsefulness();
    void LeaveCoverPoint();
    void ForceMoveTargetUpdate();
    int StartCoverPointWalk();
    void WalkToCoverPoint();
    float GetAIValueByName(const char *);
    void StopCoverPointWalk();
    void Arrived();
    void EndCoverpoint();
    void ForceToCoverPoint();
    static void InvalidateCoverPointByID(int);
    static int RegisterCoverpoint(TriggerObject *);
    static void ResetCoverpoints();
    float heuristicScore;      // +0x10
    unsigned char unknown14[4];
    BSObject *coverScript;     // +0x18; the chosen cover point's script object.
    int arrived;               // +0x1c
    int stopping;              // +0x20; set by StopBehavior, cleared by ReleaseResources.
    int ended;                 // +0x24
    CCoverPoint *coverPoint;   // +0x28
    CAISoldierObject *soldier; // +0x2c
    float field30;             // +0x30; cleared by the constructor.
    unsigned char unknown34[0x40 - 0x34];
    CVector3 moveTarget;       // +0x40
    int forced;                // +0x50
    int field54, field58;      // +0x54 and +0x58, cleared when walking to cover starts.
    unsigned char unknown5c[4];
};

#endif
