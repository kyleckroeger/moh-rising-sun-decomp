// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// Follows the player. Type 2.
#ifndef GAME_CBUDDY_FOLLOW_BEHAVIOR_H
#define GAME_CBUDDY_FOLLOW_BEHAVIOR_H
#include "CBehavior.h"
class CAIActivityZone;

class CBuddyFollowBehavior : public CBehavior {
  public:
    CBuddyFollowBehavior(CAIActivityZone *);
    virtual ~CBuddyFollowBehavior();
    virtual void Enable();
    virtual void Disable();
    virtual float GetCurrentHeuristicScore();
    virtual int GetHeuristicUpdateFrequency();
    virtual int UpdateHeuristicScore();
    virtual int StartBehavior();
    virtual void StopBehavior(bool);
    virtual int GetCapabilities(ECapability);
    virtual int GetType();
    void BumpPlayer();
    void CantReachTarget();
    void FinishedMovingAway();
    void SetDistances(float, float, float, float);
    void EnterBuddyTeleportArea(int);
    void ExitBuddyTeleportArea(int);
    int IsBuddyInArea(int);
    float UpdateDistanceToPlayer();
    float GetStopDistance();
    float GetStartDistance();
    static void RegisterBuddyFollowObject(BSObject *, float, float, float, float);
    float heuristicScore;           // +0x10
    float stopDistance;             // +0x14; state 4 uses stopAttackDistance instead.
    float moveThreshold;            // +0x18; state 4 uses breakOffAttackDistance instead.
    float breakOffAttackDistance;   // +0x1c
    float stopAttackDistance;       // +0x20
    int stopped;                    // +0x24; set by StopBehavior, cleared by StartBehavior.
    int cantReachTarget;            // +0x28
    float cantReachExpireTime;      // +0x2c
    int distancesSet;               // +0x30; keeps Enable from restoring the defaults.
    CAIActivityZone *activityZone;  // +0x34
    int teleportArea;               // +0x38
    int teleportAreaCount;          // +0x3c
    int movingAway;                 // +0x40; set by BumpPlayer.
    float movingAwayExpireTime;     // +0x44
    static BSObject *m_pBuddyFollowObject;
    static float m_defaultStopDistance;
    static float m_defaultMoveThreshold;
    static float m_defaultBreakOffAttackDistance;
    static float m_defaultStopAttackDistance;
};

#endif
