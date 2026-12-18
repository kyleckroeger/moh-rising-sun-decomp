// AI-assisted reconstruction from GR8E69 alarm.cpp. See docs/Script.md.
#include "AlarmList.h"
#include "ScriptBuiltins.h"
#include "SceneNode.h"
#include "CVector3.h"

extern "C" float sqrtf(float);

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
        int script = (*best).alarm->GetScriptObject();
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
