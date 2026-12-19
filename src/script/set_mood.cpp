// Codex-assisted adaptation from Frontline src/game/bsbifunc.cpp (CC0).
// See docs/research/frontline-scripts.md for GR8E69 differences.
#include "ScriptBuiltins.h"
#include "SceneObjects.h"
#include <stdlib.h>

void BIFunc_SetMood(int **stack, void *object) {
    int *args = *stack - g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int mood = args[1];
    CSoldierObject *soldier = ((ISceneNode *)object)->AsSoldierObject();
    int chance;
    switch (mood) {
    case 6:
        soldier->SetExpression((EExpressionType)8, 1.0f);
        soldier->jaw.SetMotionType((EJawType)7);
        soldier->SetBlink(3);
        break;
    case 0:
        soldier->SetExpression((EExpressionType)4, 1.0f);
        chance = rand() % 100;
        if (chance < 50)
            soldier->jaw.SetMotionType((EJawType)5);
        else
            soldier->jaw.SetMotionType((EJawType)6);
        soldier->SetBlink(1);
        break;
    case 1:
        chance = rand() % 100;
        if (chance < 50) {
            soldier->SetExpression((EExpressionType)3, 1.0f);
            chance = rand() % 100;
            if (chance < 50)
                soldier->jaw.SetMotionType((EJawType)5);
            else
                soldier->jaw.SetMotionType((EJawType)6);
        } else {
            soldier->SetExpression((EExpressionType)1, 1.0f);
            chance = rand() % 100;
            if (chance < 30)
                soldier->jaw.SetMotionType((EJawType)6);
            else
                soldier->jaw.SetMotionType((EJawType)5);
        }
        soldier->SetBlink(3);
        break;
    case 2:
        soldier->SetExpression(*(EExpressionType *)soldier->unknown_10e8, 1.0f);
        chance = rand() % 100;
        if (chance < 20)
            soldier->jaw.SetMotionType((EJawType)3);
        else if (chance < 60)
            soldier->jaw.SetMotionType((EJawType)2);
        else
            soldier->jaw.SetMotionType((EJawType)6);
        soldier->SetBlink(4);
        break;
    case 3:
        chance = rand() % 100;
        if (chance < 50)
            soldier->SetExpression((EExpressionType)11, 1.0f);
        else
            soldier->SetExpression((EExpressionType)8, 0.7f);
        soldier->jaw.SetMotionType((EJawType)1);
        soldier->SetBlink(0);
        break;
    case 4:
        soldier->SetExpression((EExpressionType)8, 0.7f);
        soldier->SetBlink(7);
        soldier->jaw.SetMotionType((EJawType)0);
        break;
    case 5:
        chance = rand() % 100;
        if (chance < 20) {
            soldier->SetExpression((EExpressionType)8, 0.7f);
            soldier->SetBlink(8);
            soldier->jaw.SetMotionType((EJawType)4);
        } else if (chance < 60) {
            soldier->SetExpression((EExpressionType)8, 0.7f);
            soldier->SetBlink(7);
            soldier->jaw.SetMotionType((EJawType)0);
        } else {
            soldier->SetExpression((EExpressionType)11, 0.8f);
            soldier->SetBlink(0);
            soldier->jaw.SetMotionType((EJawType)1);
        }
        break;
    default:
        soldier->SetExpression((EExpressionType)0, 1.0f);
        soldier->jaw.SetMotionType((EJawType)0);
        soldier->SetBlink(1);
        break;
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
