// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "GrenadeResponseLists.h"
#include "ScriptTimers.h"
#include "ScriptStartup.h"

extern const char *g_runaway_script;
extern const char *g_respond_script;

int CGrenadeResponseBehavior::StartBehavior() {
    caught = 0;
    if (heuristicScore <= 0.0f)
        return 0;
    if (!g_scene.IsNodeInScene(grenade)) {
        grenade = 0;
        responseEvent = -1;
        heuristicScore = 0.0f;
        args = 0;
        return 0;
    }
    if (responseEvent == 176) {
        CreateBSObject(g_runaway_script, &responseScript, 0, 0, 0);
        finished = 0;
        BSObjectTriggerEvent(aiObject->scriptObject, 336, 0, responseScript, true);
        BSObjectTriggerEvent(responseScript, 41, 0, 0, true);
        BSObjectTriggerEvent(responseScript, 269, grenade, aiObject->scriptObject, true);
    } else {
        if (args->object && (!args->object->gameObject.Get() || !args->object->gameObject->GetSceneNode()))
            args->object = 0;
        CreateBSObject(g_respond_script, &responseScript, 0, 0, 0);
        finished = 0;
        BSObjectTriggerEvent(aiObject->scriptObject, 336, 0, responseScript, true);
        BSObjectTriggerEvent(responseScript, 41, 0, 0, true);
        BSObjectTriggerEvent(responseScript, 269, 0, aiObject->scriptObject, true);
        BSObjectTriggerEvent(responseScript, responseEvent, args, aiObject->scriptObject, true);
    }
    return 1;
}
