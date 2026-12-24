// AI-assisted GR8E69 reconstruction. See docs/research/frontend-popup-display.md.
#include "Objectives.h"

// Objective numbers are one-based. Reject zero via unsigned underflow.
#define OBJECTIVE_INDEX_OR_RETURN(id) \
    do {                              \
        if (--(id) >= 10)             \
            return;                   \
    } while (false)

void CPlayerObjectives::AddObjective(unsigned int id, unsigned int message, bool bonus, bool shown, bool completed) {
    OBJECTIVE_INDEX_OR_RETURN(id);
    objectives[id].prompt = g_pPopUpMessageHandler->tables[0].GetString(message);
    objectives[id].completed = completed;
    objectives[id].promptLength = g_pPopUpMessageHandler->tables[0].GetStringLength(message);
    objectives[id].bonus = bonus;
    objectives[id].shown = shown;
    if (bonus) ++bonusCount;
    else ++mainCount;
}

void CPlayerObjectives::ShowObjective(unsigned int id) {
    OBJECTIVE_INDEX_OR_RETURN(id);
    objectives[id].shown = 1;
}

void CPlayerObjectives::ChangeObjectivePrompt(unsigned int id, unsigned int message) {
    OBJECTIVE_INDEX_OR_RETURN(id);
    objectives[id].prompt = g_pPopUpMessageHandler->tables[0].GetString(message);
}

#undef OBJECTIVE_INDEX_OR_RETURN
