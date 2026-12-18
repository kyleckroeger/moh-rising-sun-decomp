// AI-assisted reconstruction from GR8E69. See docs/TriggerObject.md.
#include "Proximity.h"
#include "CameraShake.h"

void TriggerSpecialCaseEnter(BSGO_Basic *object, unsigned short id, bool) {
    TriggerObject *trigger = &g_pTriggerObjects[id];
    xyzProperty_Struct *data = trigger->properties.legacy;
    if (data->field0c == 5 && ((MOH_core_Struct *)data)->field48 == 0x2070a66d)
        ((CPlayerObject *)object->GetSceneNode())->SetClimbingState(true);
}

void TriggerSpecialCaseExit(BSGO_Basic *object, unsigned short id, bool) {
    TriggerObject *trigger = &g_pTriggerObjects[id];
    xyzProperty_Struct *data = trigger->properties.legacy;
    if (data->field0c == 5 && ((MOH_core_Struct *)data)->field48 == 0x2070a66d)
        ((CPlayerObject *)object->GetSceneNode())->SetClimbingState(false);
}
