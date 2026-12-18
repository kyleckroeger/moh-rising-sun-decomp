// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "SceneObjects.h"
#include "SceneNode.h"
#include "Weapon.h"
#include "AIBehavior.h"
#include "ScriptTimers.h"
#include "TriggerObject.h"
#include "BSGameObject.h"
#include "ScriptRuntime.h"

// Same prefix used by CAITactics.
struct CoverScriptData {
    unsigned char unknown00[0x40];
    int aggression;
    unsigned char unknown44[0x60 - 0x44];
    float engagementRange;
};

CCoverPoint *CCoverpointBehavior::ChooseCoverpoint() {
    CoverScriptData *data = (CoverScriptData *)aiObject->filter->scriptObject->gameObject->GetScriptData();
    CCoverPoint *point;
    if (data->aggression == 2) {
        point = ChooseCoverPoint(CoverSelection0, 0, 25.0f, data->engagementRange);
        if (!point)
            point = ChooseCoverPoint(CoverSelection1, 0, 25.0f, data->engagementRange);
        if (!point)
            point = ChooseCoverPoint(CoverSelection6, 0, 25.0f, data->engagementRange);
    } else if (data->aggression == 0) {
        point = ChooseCoverPoint(CoverSelection5, 0, 25.0f, data->engagementRange);
        if (!point)
            point = ChooseCoverPoint(CoverSelection4, 0, 25.0f, data->engagementRange);
        if (!point)
            point = ChooseCoverPoint(CoverSelection6, 0, 25.0f, data->engagementRange);
    } else {
        point = ChooseCoverPoint(CoverSelection6, 0, 25.0f, data->engagementRange);
    }
    if (point && ((TriggerObject *)point)->scriptObject->nativeObject->GetEnum("Style") == 5) {
        if (((CAIObjectInterface *)aiObject)->GetSceneNode()->AsSoldierObject()->GetCurrentWeaponType() == 1)
            return 0;
    }
    return point;
}
