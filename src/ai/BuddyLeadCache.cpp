// AI-assisted reconstruction from GR8E69. See docs/research/mounted-ai.md.
#include "profile.h"
#include "AIBehavior.h"
#include "TriggerObject.h"
#include <map>

typedef _STL::map<int, Checkpoint_t *> CheckpointMap;
extern CheckpointMap g_checkpointMap;
extern int g_pNumTriggers;
extern TriggerObject g_pTriggerObjects[];

// BuddyCheckpoints.cpp reads the same two field names in this file's literal pool.
static const char isFirst[] __attribute__((section(".rodata.checkpoint"), aligned(4))) = { 'I', 's', 'F', 'i', 'r', 's', 't', 0 };
static const char nextNode[] __attribute__((section(".rodata.checkpoint"), aligned(4))) = { 'N', 'e', 'x', 't', 'N', 'o', 'd', 'e', 'I', 'D', 0 };

void CBuddyLeadBehavior::CacheBuddyLeadTriggers() {
    int first = 0;
    for (TriggerObject *trigger = g_pTriggerObjects; trigger != g_pTriggerObjects + g_pNumTriggers; trigger++) {
        if (trigger->flagBits & 0x08000000) {
            int id = trigger->GetInt("NodeID");
            Checkpoint_t *checkpoint = new Checkpoint_t;
            checkpoint->trigger = trigger;
            checkpoint->reached = 0;
            g_checkpointMap[id] = checkpoint;
            if (trigger->GetBool(isFirst))
                first = id;
        }
    }
    if (g_checkpointMap.size()) {
        unsigned int order = 0;
        Checkpoint_t *checkpoint = g_checkpointMap[first];
        checkpoint->order = order;
        unsigned int id = checkpoint->trigger->GetInt(nextNode);
        while (id) {
            ++order;
            checkpoint = g_checkpointMap[id];
            checkpoint->order = order;
            id = checkpoint->trigger->GetInt(nextNode);
        }
    }
}
