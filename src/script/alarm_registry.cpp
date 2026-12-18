// AI-assisted reconstruction from GR8E69 alarm.cpp. See docs/Script.md.
#include "AlarmList.h"
#include "ScriptBuiltins.h"
#include "ScriptTimers.h"

void BIFunc_RegisterAlarm(int **stack, void *object) {
    // The script must respect the fixed capacity once the pool exists.
    if (!g_alarms.capacity)
        g_alarms.reserve(15);
    AlarmRecord record;
    record.alarm = (ISceneNode *)object;
    record.occupant = 0;
    g_alarms.push_back(record);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_UnregisterAlarm(int **stack, void *object) {
    AlarmList::iterator it;
    for (it = g_alarms.begin(); it != g_alarms.end(); ++it) {
        if ((*it).alarm == object) {
            if ((*it).occupant)
                BSObjectTriggerEvent((*it).occupant, 233, 0, (*it).occupant, false);
            g_alarms.erase(it);
            break;
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
