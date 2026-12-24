// AI-assisted partial reconstruction from GR8E69. See docs/Behaviors.md.
#if defined(DECOMP_COMPARE)
#include "BotArea.h"
#include "TriggerObject.h"
#include <string.h>

void DebugMsg(const char *, ...);
CBotArea *GetBotArea(short);
void SetJumpLinks(JumpData *);
extern unsigned int g_pNumTriggers;
extern TriggerObject g_pTriggerObjects[];
extern JumpData s_JumpData[];
static signed char s_JumpPtID[32];
static int s_nJumpPoints;

void InitJumpPoints() {
    static int bFindGapJumps = 1;
    for (int i = 0; i < g_iNumPathFindingAreas; ++i)
        GetBotArea(i)->jumpIndex = -1;
    s_nJumpPoints = 0;
    if (!bFindGapJumps)
        return;
    unsigned int i;
    for (i = 0; i < g_pNumTriggers; ++i) {
        TriggerObject &trigger = g_pTriggerObjects[i];
        if (strcmp(trigger.GetClassName(), "JumpFrom") == 0) {
            CVector3 position;
            trigger.GetPosition(position);
            s_JumpData[s_nJumpPoints].StartPoint() = position;
            s_JumpPtID[s_nJumpPoints] = trigger.GetInt("ID");
            ++s_nJumpPoints;
        }
    }

    for (i = 0; i < g_pNumTriggers; ++i) {
        TriggerObject &trigger = g_pTriggerObjects[i];
        JumpData *jumps = s_JumpData;
        if (strcmp(trigger.GetClassName(), "JumpTo") == 0) {
            CVector3 position;
            trigger.GetPosition(position);
            int found;
            do {
                found = 0;
            } while (false);
            int j = 0;
            const CVector3 *landing = &position;
            int id = trigger.GetInt("ID");
            for (; j < s_nJumpPoints; ++j) {
                JumpData *entry = jumps + j;
                float distance = entry->StartPoint().DistanceSquaredXY(position);
                if (id == s_JumpPtID[j] && !(distance >= 100.0f)) {
                    jumps[j].JumpPoint() = position;
                    SetJumpLinks(entry);
                    found = 1;
                    break;
                }
            }
            if (!found)
                DebugMsg("Failed to find matching JumpFrom for JumpTo ID = %d at (%.2f, %.2f, %.2f)\n",
                         id, position.x, position.y, landing->z);
        }
    }
}
#endif
