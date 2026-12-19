// AI-assisted reconstruction from GR8E69. See docs/Script.md.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "SceneObjects.h"

// Descriptive storage annotations for literals shared with original context.
static const char leftHand[]
    __attribute__((section(".rodata.left_hand"), aligned(4))) = "lt_hand";
static const char rightHand[]
    __attribute__((section(".rodata.right_hand"), aligned(4))) = "rt_hand";

void BIFunc_AttachMMGProp(int **stack, void *) {
    char *name = 0;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *object = (BSObject *)*(*stack - (count - 1));
    BSObject *item = (BSObject *)*(*stack - (count - 2));
    int hand = *(*stack - (count - 3));
    int flags = *(*stack - (count - 4));
    CAnimObjectInterface *owner = (CAnimObjectInterface *)object->gameObject->GetSceneNode()->AsSoldierObject();
    CStaticObject *prop = item->gameObject->GetSceneNode()->AsStaticObject();
    switch (hand) {
    case 0:
        name = (char *)leftHand;
        break;
    case 1:
        name = (char *)rightHand;
        break;
    }
    owner->AttachObject(prop, name, flags);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}

void BIFunc_DetachMMGProp(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    BSObject *object = (BSObject *)*(*stack - (count - 1));
    int hand = *(*stack - (count - 2));
    CAnimObjectInterface *owner = (CAnimObjectInterface *)object->gameObject->GetSceneNode()->AsSoldierObject();
    char *name = 0;
    switch (hand) {
    case 0:
        name = (char *)leftHand;
        break;
    case 1:
        name = (char *)rightHand;
        break;
    }
    owner->DetachObject(name);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
