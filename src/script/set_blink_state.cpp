// Codex-assisted adaptation from Frontline src/game/bsbifunc.cpp (CC0).
// See docs/research/frontline-scripts.md for GR8E69 differences.
#include "ScriptBuiltins.h"
#include "SceneObjects.h"

// Same timing fields as CSoldierObject::SetBlink in SoldierExpression.cpp.
// GR8E69 inlines the stores in this wrapper.
static inline void SetBlink(CSoldierObject *soldier, int state) {
    switch (state) {
    case 0:
        soldier->blinkMinInterval = 0.0f;
        soldier->blinkMaxInterval = 0.0f;
        soldier->blinkCloseTime = 0.0f;
        soldier->blinkOpenTime = 0.0f;
        soldier->blinkHoldTime = 86400.0f;
        break;
    case 1:
        soldier->blinkMinInterval = 2.0f;
        soldier->blinkMaxInterval = 4.0f;
        soldier->blinkHoldTime = soldier->blinkOpenTime = soldier->blinkCloseTime = 0.1f;
        break;
    case 6:
        soldier->blinkMinInterval = 2.0f;
        soldier->blinkMaxInterval = 4.0f;
        soldier->blinkCloseTime = 1.5f;
        soldier->blinkOpenTime = 0.5f;
        soldier->blinkHoldTime = 0.5f;
        break;
    case 2:
    case 3:
        soldier->blinkMinInterval = 1.0f;
        soldier->blinkMaxInterval = 2.0f;
        soldier->blinkHoldTime = soldier->blinkOpenTime = soldier->blinkCloseTime = 0.017f;
        break;
    case 4:
        soldier->blinkMinInterval = 0.5f;
        soldier->blinkMaxInterval = 2.0f;
        soldier->blinkHoldTime = soldier->blinkOpenTime = soldier->blinkCloseTime = 0.017f;
        break;
    case 5:
        soldier->blinkMinInterval = 2.0f;
        soldier->blinkMaxInterval = 6.0f;
        soldier->blinkHoldTime = soldier->blinkOpenTime = soldier->blinkCloseTime = 0.017f;
        break;
    case 8:
        soldier->blinkMinInterval = 0.0f;
        soldier->blinkMaxInterval = 0.0f;
        soldier->blinkCloseTime = 0.0f;
        soldier->blinkOpenTime = 0.0f;
        soldier->blinkHoldTime = 86400.0f;
        break;
    case 7:
        soldier->blinkMinInterval = 0.0f;
        soldier->blinkMaxInterval = 0.0f;
        soldier->blinkCloseTime = 86400.0f;
        soldier->blinkOpenTime = 0.0f;
        soldier->blinkHoldTime = 0.5f;
        break;
    default:
        soldier->blinkMinInterval = 2.0f;
        soldier->blinkMaxInterval = 5.0f;
        soldier->blinkHoldTime = soldier->blinkOpenTime = soldier->blinkCloseTime = 0.017f;
        break;
    }
    soldier->blinkTimer = 0.0f;
}

void BIFunc_SetBlinkState(int **stack, void *object) {
    int state = *(*stack - (g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount - 1));
    CSoldierObject *soldier = ((ISceneNode *)object)->AsSoldierObject();
    SetBlink(soldier, state);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
