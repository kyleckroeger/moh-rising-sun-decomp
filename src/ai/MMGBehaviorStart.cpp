// AI-assisted reconstruction from GR8E69. See docs/research/mounted-ai.md.
#include "AIBehavior.h"
#include "TriggerObject.h"
#include "ScriptRuntime.h"
#include "ScriptTimers.h"
#include "SceneNode.h"

bool CanClaimMMG(TriggerObject *, CAIObject *);

int CMountedMachineGunBehavior::StartBehavior() {
    BSObject *actor = aiObject->filter->GetScriptObject();
    if (aiObject->highLevelState == 4)
        SetBehaviorStyle((EAIHighLevelState)4);
    else
        SetBehaviorStyle((EAIHighLevelState)3);
    if (!gunScript) {
        TriggerObject *trigger = ChooseMMGPoint();
        if (!trigger || IsMGUsed(trigger) || !CanClaimMMG(trigger, aiObject)) {
            heuristicScore = 0.0f;
            return 0;
        }
        gunScript = trigger->scriptObject;
        gunLink = trigger->GetInt("MMGLink");
        ISceneNode *gun = (ISceneNode *)GetGunByLinkCode(gunLink);
        BSObject *script = (BSObject *)gun->GetScriptObject();
        maxHorizontalAngle = script->nativeObject->GetFloat("MaxHorizontalAngle");
        if (!(maxHorizontalAngle <= 45.0f))
            maxHorizontalAngle = 45.0f;
        maxHorizontalAngle *= 0.01745329425f;
        MarkMGAsUsed(trigger, true);
    }
    field44 = hitFromBehind = forced = 0;
    BSObjectTriggerEvent(gunScript, 269, (void *)behaviorStyle, actor, true);
    BSObjectTriggerEvent(actor, 336, 0, gunScript, true);
    return 1;
}
