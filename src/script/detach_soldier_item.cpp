// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "SceneObjects.h"
#include "Weapon.h"

// Descriptive storage annotations for literals shared with original context.
static const char leftHand[]
    __attribute__((section(".rodata.left_hand"), aligned(4))) = "lt_hand";
static const char rightHand[]
    __attribute__((section(".rodata.right_hand"), aligned(4))) = "rt_hand";

static const char gun[]
    __attribute__((section(".rodata.gun"), aligned(4))) = "JO_gun";
static const char prop[]
    __attribute__((section(".rodata.prop"), aligned(4))) = "JO_prop";

void DelayDestroyObject(BSGO_Basic *);

void DetachFromSoldier(int slot, bool drop, ISceneNode *node) {
    // The scoped animation interface exposes the detached pointer as a word.
    CStaticObjectInterface *item = 0;
    switch (slot) {
    case 0:
        item = (CStaticObjectInterface *)
            ((CAnimObjectInterface *)node->AsSoldierObject())->DetachObject((char *)leftHand);
        break;
    case 1:
        item = (CStaticObjectInterface *)
            ((CAnimObjectInterface *)node->AsSoldierObject())->DetachObject((char *)rightHand);
        break;
    case 2:
        item = (CStaticObjectInterface *)
            ((CAnimObjectInterface *)node->AsSoldierObject())->DetachObject((char *)gun);
        break;
    case 3:
        item = (CStaticObjectInterface *)
            ((CAnimObjectInterface *)node->AsSoldierObject())->DetachObject((char *)prop);
        break;
    }
    if (item) {
        if (drop) {
            g_scene.Add(*item, 0);
            CWeapon *weapon = (CWeapon *)item->AsWeaponObject();
            if (weapon)
                weapon->forceProximityUpdate = 1;
        } else if (item->GetScriptObject()) {
            BSGO_Basic *game = ((BSObject *)item->GetScriptObject())->gameObject.Get();
            if (game)
                DelayDestroyObject(game);
        }
    }
}
