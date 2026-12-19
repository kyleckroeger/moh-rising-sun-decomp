// Codex-assisted adaptation from Frontline src/game/bsbifunc.cpp (CC0).
// See docs/research/frontline-scripts.md for GR8E69 differences.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "TriggerObject.h"
#include "CVector3.h"

extern BSGO_Basic *g_pBoxList;
extern BSGO_Basic *g_pTankList;
extern "C" float sqrtf(float);

// Same field literal as the accepted script_soldier_attach context.
static const char idField[]
    __attribute__((section(".rodata.id_field"), aligned(4))) = { 'I', 'D', 0 };

void BIFunc_GetPropById(int **stack, void *) {
    CVector3 position;
    CVector3 delta;
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int id = *(*stack - (count - 1));
    BSObject *self = (BSObject *)*(*stack - (count - 2));
    if (!self)
        self = g_pBSObject;
    if (self->gameObject)
        self->gameObject->GetSceneNode()->GetPosition(position);
    else
        self->nativeObject->GetPosition(position);
    BSObject *closest = 0;
    float best = 1000.0f;
    BSGO_Basic *user;
    for (user = g_pBoxList; user; user = user->next) {
        if (user->GetSceneNode() && user->GetSceneNode()->GetScriptObject() &&
            ((BSObject *)user->GetSceneNode()->GetScriptObject())->nativeObject->GetInt(idField) == id) {
            ISceneNode *node = user->GetSceneNode();
            BSObject *script = (BSObject *)user->GetSceneNode()->GetScriptObject();
            if (script != self) {
                node->GetPosition(delta);
                delta -= position;
                if (!(sqrtf(delta.LengthSquared()) >= best)) {
                    closest = script;
                    best = sqrtf(delta.LengthSquared());
                }
            }
        }
    }
    if (!closest) {
        for (user = g_pTankList; user; user = user->next) {
            if (user->GetSceneNode() && user->GetSceneNode()->GetScriptObject() &&
                ((BSObject *)user->GetSceneNode()->GetScriptObject())->nativeObject->GetInt(idField) == id) {
                ISceneNode *node = user->GetSceneNode();
                BSObject *script = (BSObject *)user->GetSceneNode()->GetScriptObject();
                if (script != self) {
                    node->GetPosition(delta);
                    delta -= position;
                    if (!(sqrtf(delta.LengthSquared()) >= best)) {
                        closest = script;
                        best = sqrtf(delta.LengthSquared());
                    }
                }
            }
        }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = (int)closest;
}
