// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "SceneNode.h"
#include "SceneObjects.h"
#include "ScriptRuntime.h"
#include "AITargeting.h"

// The property name also occurs in the earlier query. The height literal
// ends the pool immediately before GetDistanceToObjectFromTrigger's 1.0.
static const char hitPoints[] __attribute__((section(".rodata.hp"), aligned(4))) =
    { 'H', 'i', 't', 'P', 'o', 'i', 'n', 't', 's', 0 };
static const float height[1] __attribute__((section(".rodata.height"), aligned(4))) = { 0.5f };

static inline void RaiseTarget(CVector3 &position) {
    position.z += height[0];
}

int SetObjInfo(int which, void *object, void *value, ISceneNode *node) {
    BSObject *target = (BSObject *)object;
    int number = (int)value;
    switch (which) {
    case 2: {
        BSObject *player = (BSObject *)((ISceneNode *)g_scene.GetPlayer(0))->GetScriptObject();
        if (player) {
            float *hp = (float *)player->gameObject->GetScriptData();
            if (player->nativeObject && hp) {
                float limit = player->nativeObject->GetInt(hitPoints);
                float sum = *hp + number;
                if (!(sum <= limit))
                    sum = limit;
                if (!(sum >= 0.0f))
                    sum = 0.0f;
                *hp = sum;
                return 1;
            }
        }
        break;
    }
    case 4:
        node->AsSoldierObject()->SetCurrentWeapon(number & ~128, number / 128, false);
        return 1;
    case 5: {
        CSoldierObject *soldier = node->AsSoldierObject();
        if (soldier)
            soldier->field_338 = number ? 1 : 0;
        break;
    }
    case 6: {
        // The fallback reads target->nativeObject even when the game object is absent.
        CAIObject *ai = node->GetAIObject();
        ISceneNode *other = 0;
        BSGO_Basic *gameObject = 0;
        if (target)
            gameObject = target->gameObject.Get();
        if (gameObject)
            other = gameObject->GetSceneNode();
        CVector3 position;
        if (other) {
            other->GetPosition(position);
            RaiseTarget(position);
            ai->targeting.SetLastSeenTargetPosition(position);
        } else if (target->nativeObject) {
            target->nativeObject->GetPosition(position);
            ai->targeting.SetLastSeenTargetPosition(position);
        }
        break;
    }
    }
    return 0;
}
