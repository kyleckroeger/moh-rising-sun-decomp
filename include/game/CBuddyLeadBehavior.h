// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
// Leads the player from checkpoint to checkpoint. Type 1.
#ifndef GAME_CBUDDY_LEAD_BEHAVIOR_H
#define GAME_CBUDDY_LEAD_BEHAVIOR_H
#include "CBehavior.h"
class TriggerObject;

// A buddy-lead checkpoint record: only its prefix is observed. The tag is original.
struct Checkpoint_t {
    TriggerObject *trigger; // +0x0
    unsigned int order;     // +0x4; the player reaching a checkpoint marks every one of lower or equal order.
    int reached;            // +0x8
};
typedef Checkpoint_t BuddyLeadCheckpoint;
class CBuddyLeadBehavior : public CBehavior {
  public:
    CBuddyLeadBehavior();
    virtual ~CBuddyLeadBehavior();
    virtual float GetCurrentHeuristicScore();
    virtual int GetHeuristicUpdateFrequency();
    virtual int UpdateHeuristicScore();
    virtual int StartBehavior();
    virtual void StopBehavior(bool);
    virtual int GetCapabilities(ECapability);
    virtual int GetType() { return 1; }
    static TriggerObject *GetBuddyLeadCheckpointFromID(int);
    void HandleCheckpointReachedByBuddy(int);
    static void HandleCheckpointReachedByPlayer(int);
    static void CacheBuddyLeadTriggers();
    int checkpointDone;   // +0x10
    int finished;         // +0x14
    float heuristicScore; // +0x18
    Checkpoint_t *currentCheckpoint; // +0x1c
};

#endif
