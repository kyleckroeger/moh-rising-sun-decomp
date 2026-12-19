// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "AITargeting.h"

struct GrenadeShotData {
    unsigned char unknown00[0xb0];
    float result;
};

static inline int ChooseThrow(CAIObject *ai, EGrenadeThrow type, float &result) {
    if (ai->targeting.HasValidTarget()) {
        if ((type & 1) && (result = ai->targeting.TestGrenadeShot(0.3490659f)) != -1.0f)
            return 1;
        if ((type & 2) && (result = ai->targeting.TestGrenadeShot(0.78539824f)) != -1.0f)
            return 2;
        if ((type & 4) && (result = ai->targeting.TestGrenadeShot(0.087266475f)) != -1.0f)
            return 4;
    }
    return 0;
}

int SetUpGrenadeShot(EGrenadeThrow type, ISceneNode *node) {
    CAIObject *ai = node->GetAIDoodad()->filter->object;
    // GR8E69 copies this slot even when no throw was tried.
    float result;
    int selected = ChooseThrow(ai, type, result);
    GrenadeShotData *data = (GrenadeShotData *)((BSObject *)node->GetScriptObject())->gameObject->GetScriptData();
    data->result = result;
    return selected;
}
