// AI-assisted reconstruction from GR8E69. See docs/research/bot-weapons.md.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "AITargeting.h"
#include "CameraShake.h"

void BIFunc_CanMeleeTarget(int **stack, void *) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *target = (BSObject *)args[1];
    int result = 0;
    if (target && target->gameObject && target->gameObject->GetSceneNode() &&
        target->gameObject->GetSceneNode()->GetAIObject() &&
        (((CAIObjectInterface *)target->gameObject->GetSceneNode()->GetAIObject())->AsAISoldierObject() ||
         ((CAIObjectInterface *)target->gameObject->GetSceneNode()->GetAIObject())->AsAIPlayerObject())) {
        CPlayerObject *player = target->gameObject->GetSceneNode()->AsPlayerObject();
        result = 1;
        if (player && (player->pathFlags & 0x8000))
            result = 0;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}
