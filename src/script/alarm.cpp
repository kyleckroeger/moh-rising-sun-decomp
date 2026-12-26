// AI-assisted reconstruction from GR8E69 alarm.cpp. See docs/Script.md.
#include "GameObjects.h"
#include "AlarmList.h"
#include "CVector3.h"
#include "SceneNode.h"
#include "ScriptBuiltins.h"
#include "ScriptTimers.h"

extern "C" float sqrtf(float);

AlarmList g_alarms;
static int g_alarm_activated = 0;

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

static inline void Subtract(CVector3 &delta, const CVector3 &a, const CVector3 &b) {
    delta.x = a.x - b.x;
    delta.y = a.y - b.y;
    delta.z = a.z - b.z;
}

static float GetDistanceToAlarm(ISceneNode *node, ISceneNode *alarm) {
    CVector3 a, b, delta;
    node->GetPosition(a);
    alarm->GetPosition(b);
    Subtract(delta, a, b);
    return sqrtf(delta.LengthSquared());
}

void BIFunc_GetClosestAlarm(int **stack, void *object) {
    AlarmList::iterator it, best = g_alarms.end();
    float closest = 50.0f;
    for (it = g_alarms.begin(); it != g_alarms.end(); ++it) {
        float distance = GetDistanceToAlarm((ISceneNode *)object, (*it).alarm);
        if (!(distance >= closest) && !(*it).occupant) {
            best = it;
            closest = distance;
        }
    }
    if (best != g_alarms.end()) {
        int script = (int)(*best).alarm->GetScriptObject();
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        **stack = script;
    } else {
        *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
        **stack = 0;
    }
}

void BIFunc_AlarmIsAvailable(int **stack, void *object) {
    int available = g_alarms.count > 0;
    if (available) {
        AlarmList::iterator it, best = g_alarms.end();
        float closest = 50.0f;
        for (it = g_alarms.begin(); it != g_alarms.end(); ++it) {
            float distance = GetDistanceToAlarm((ISceneNode *)object, (*it).alarm);
            if (!(distance >= closest) && !(*it).occupant) {
                best = it;
                closest = distance;
            }
        }
        if (best == g_alarms.end())
            available = 0;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = available;
}

void BIFunc_IsAlarmActivated(int **stack, void *) {
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = g_alarm_activated;
}

void BIFunc_SetAlarmActivated(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    g_alarm_activated = args[1];
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
