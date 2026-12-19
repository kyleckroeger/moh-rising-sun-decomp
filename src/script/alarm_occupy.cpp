// AI-assisted reconstruction from GR8E69 alarm.cpp. See docs/research/frontline-retune.md.
#include "AlarmList.h"
#include "ScriptBuiltins.h"
#include "SceneNode.h"

void BIFunc_SetAlarmOccupy(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *alarm = (BSObject *)*(*stack - (count - 1));
    int occupy = *(*stack - (count - 2));
    ISceneNode *soldier = (ISceneNode *)((ISceneNode *)object)->AsSoldierObject();
    BSObject *script = (BSObject *)soldier->GetScriptObject();
    AlarmList::iterator it;
    for (it = g_alarms.begin(); it != g_alarms.end(); ++it) {
        if ((BSObject *)(*it).alarm->GetScriptObject() == alarm) {
            (*it).occupant = occupy ? script : 0;
            break;
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
