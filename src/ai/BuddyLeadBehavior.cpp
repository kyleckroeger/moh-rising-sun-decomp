// AI-assisted reconstruction from GR8E69: a buddy leading the player along checkpoints. Method names come from the
// symbol table, member names are inferred. See docs/Behaviors.md.
#include "profile.h"
#include <map>
#include "GameObjects.h"
#include "TriggerObject.h"
#include "AIBehavior.h"
#include "ScriptTimers.h"

typedef _STL::map<int, Checkpoint_t *> CheckpointMap;
static CheckpointMap g_checkpointMap;

static Checkpoint_t *GetNextCheckpoint(Checkpoint_t *);

CBuddyLeadBehavior::CBuddyLeadBehavior() : checkpointDone(0), finished(0), heuristicScore(0.0f), currentCheckpoint(0) { enabled = 0; }

CBuddyLeadBehavior::~CBuddyLeadBehavior() {}
float CBuddyLeadBehavior::GetCurrentHeuristicScore() { return heuristicScore; }
int CBuddyLeadBehavior::GetHeuristicUpdateFrequency() { return 60; }

int CBuddyLeadBehavior::UpdateHeuristicScore() {
    if (checkpointDone && currentCheckpoint->reached) {
        currentCheckpoint = GetNextCheckpoint(currentCheckpoint);
        checkpointDone = 0;
    }
    float score;
    if (checkpointDone || finished || !(currentCheckpoint || GetNextCheckpoint(0)))
        score = 0.0f;
    else
        score = 100.0f;
    float previous = heuristicScore;
    heuristicScore = score;
    return previous != score;
}

extern int g_pNumTriggers;
extern TriggerObject g_pTriggerObjects[];

void CBuddyLeadBehavior::CacheBuddyLeadTriggers() {
    int first = 0;
    for (TriggerObject *trigger = g_pTriggerObjects; trigger != g_pTriggerObjects + g_pNumTriggers; trigger++) {
        if (trigger->flagBits & 0x08000000) {
            int id = trigger->GetInt("NodeID");
            Checkpoint_t *checkpoint = new Checkpoint_t;
            checkpoint->trigger = trigger;
            checkpoint->reached = 0;
            g_checkpointMap[id] = checkpoint;
            if (trigger->GetBool("IsFirst"))
                first = id;
        }
    }
    if (g_checkpointMap.size()) {
        unsigned int order = 0;
        Checkpoint_t *checkpoint = g_checkpointMap[first];
        checkpoint->order = order;
        unsigned int id = checkpoint->trigger->GetInt("NextNodeID");
        while (id) {
            ++order;
            checkpoint = g_checkpointMap[id];
            checkpoint->order = order;
            id = checkpoint->trigger->GetInt("NextNodeID");
        }
    }
}

int CBuddyLeadBehavior::StartBehavior() {
    if (!currentCheckpoint)
        currentCheckpoint = GetNextCheckpoint(0);
    BSObject *self = aiObject->filter->GetScriptObject();
    BSObject *checkpoint = currentCheckpoint->trigger->scriptObject;
    BSObjectTriggerEvent(checkpoint, 269, 0, self, true);
    BSObjectTriggerEvent(self, 336, 0, checkpoint, true);
    return 1;
}

void CBuddyLeadBehavior::StopBehavior(bool immediate) {
    BSObject *checkpoint = currentCheckpoint->trigger->scriptObject;
    if (immediate)
        BSObjectTriggerEvent(checkpoint, 271, 0, aiObject->filter->GetScriptObject(), true);
    else
        BSObjectTriggerEvent(checkpoint, 270, 0, aiObject->filter->GetScriptObject(), true);
}

int CBuddyLeadBehavior::GetCapabilities(ECapability capability) { return capability == Capability0; }

void CBuddyLeadBehavior::HandleCheckpointReachedByBuddy(int id) {
    Checkpoint_t *reached = g_checkpointMap[id];
    if (reached == currentCheckpoint) {
        Checkpoint_t *next = GetNextCheckpoint(reached);
        if (next) {
            if (currentCheckpoint->reached) {
                StopBehavior(true);
                currentCheckpoint = next;
                StartBehavior();
            } else {
                checkpointDone = 1;
            }
        } else {
            finished = 1;
        }
    }
}

void CBuddyLeadBehavior::HandleCheckpointReachedByPlayer(int id) {
    Checkpoint_t *reached = g_checkpointMap[id];
    if (!reached->reached) {
        int mark = 1;
        CheckpointMap::iterator it(0);
        for (it = g_checkpointMap.begin(); it != g_checkpointMap.end(); ++it) {
            Checkpoint_t *checkpoint = (*it).second;
            if (checkpoint && checkpoint->order <= reached->order)
                checkpoint->reached = mark;
        }
    }
}

TriggerObject *CBuddyLeadBehavior::GetBuddyLeadCheckpointFromID(int id) { return g_checkpointMap[id]->trigger; }

static Checkpoint_t *GetNextCheckpoint(Checkpoint_t *checkpoint) {
    Checkpoint_t *next = 0;
    if (!checkpoint) {
        CheckpointMap::iterator it(0);
        for (it = g_checkpointMap.begin(); it != g_checkpointMap.end(); ++it) {
            Checkpoint_t *candidate = (*it).second;
            if (candidate && candidate->trigger->GetBool("IsFirst") == 1) {
                next = candidate;
                break;
            }
        }
    } else {
        next = g_checkpointMap[checkpoint->trigger->GetInt("NextNodeID")];
    }
    return next;
}

