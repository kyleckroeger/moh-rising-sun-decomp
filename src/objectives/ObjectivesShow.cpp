// AI-assisted GR8E69 reconstruction. See docs/research/frontend-popup-display.md.
#include "Objectives.h"

#ifdef DECOMP_COMPARE
void CPlayerObjectives::AddObjective(unsigned int id, unsigned int message, bool bonus, bool shown, bool completed) {
    --id;
    if (id > 9) return;
    objectives[id].prompt = g_pPopUpMessageHandler->tables[0].GetString(message);
    objectives[id].completed = completed;
    objectives[id].promptLength = g_pPopUpMessageHandler->tables[0].GetStringLength(message);
    objectives[id].bonus = bonus;
    objectives[id].shown = shown;
    if (bonus) ++bonusCount;
    else ++mainCount;
}
#endif

void CPlayerObjectives::ShowObjective(unsigned int id) {
    unsigned int index = id - 1;
    if (index > 9)
        return;
    objectives[index].shown = 1;
}

#ifdef DECOMP_COMPARE
void CPlayerObjectives::ChangeObjectivePrompt(unsigned int id, unsigned int message) {
    --id;
    if (id > 9) return;
    objectives[id].prompt = g_pPopUpMessageHandler->tables[0].GetString(message);
}
#endif
