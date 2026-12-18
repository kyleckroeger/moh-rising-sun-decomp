// AI-assisted reconstruction from GR8E69 alarm.cpp. See docs/Script.md.
#include "AlarmList.h"
#include "ScriptBuiltins.h"
#include "SceneNode.h"

#if defined(DECOMP_COMPARE)
void BIFunc_SetAlarmOccupy(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *alarm = (BSObject *)args[1];
    int occupy = args[2];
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
#endif
