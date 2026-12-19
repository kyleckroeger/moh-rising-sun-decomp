// AI-assisted adaptation of CC0 Frontline expression logic, verified against GR8E69.
// See docs/Script.md and docs/research/frontline-retune.md.
#include "SceneObjects.h"
#include "ScriptBuiltins.h"

static inline void SetExpression(CSoldierObject *soldier, int expression, float time) {
    if (soldier->expression.pending >= 0) {
        soldier->expression.currentTime = time;
        soldier->expression.currentRate = 0.0f;
        soldier->expression.currentBlend = time;
        soldier->expression.current = expression;
        soldier->expression.pendingTime = 0.0f;
        soldier->expression.pendingRate = 0.0f;
        soldier->expression.pendingBlend = 0.0f;
        soldier->expression.pending = -1;
    } else if (soldier->expression.current == -1) {
        soldier->expression.currentTime = time;
        soldier->expression.currentRate = time * 0.25f;
        soldier->expression.currentBlend = 0.0f;
        soldier->expression.current = expression;
    } else if (soldier->expression.current != expression) {
        soldier->expression.currentRate = -soldier->expression.currentBlend * 0.25f;
        soldier->expression.pendingTime = time;
        soldier->expression.pendingRate = time * 0.25f;
        soldier->expression.pendingBlend = 0.0f;
        soldier->expression.pending = expression;
    }
}

void BIFunc_SetExpression(int **stack, void *object) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int expression = *(*stack - (count - 1));
    float time = *(float *)(*stack - (count - 2));
    CSoldierObject *soldier = ((ISceneNode *)object)->AsSoldierObject();
    SetExpression(soldier, expression, time);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = -1;
}
