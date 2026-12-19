// Codex-assisted adaptation from Frontline src/game/bsbifunc.cpp (CC0).
// See docs/research/frontline-scripts.md for GR8E69 differences.
#include "ScriptBuiltins.h"
#include "SceneObjects.h"

void BIFunc_MechFollowPath(int **stack, void *object) {
    CStaticObject *mech = ((ISceneNode *)object)->AsStaticObject();
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int path = *(*stack - (count - 1));
    bool flag1 = *(bool *)(*stack - (count - 2));
    bool flag2 = *(bool *)(*stack - (count - 3));
    int speed = *(*stack - (count - 4));
    bool reverse;
    if (speed > 1000) {
        speed -= 1000;
        reverse = true;
    } else {
        reverse = false;
    }
    float velocity = speed * 0.0166833512f;
    int accel = *(*stack - (count - 5));
    float acceleration = ((accel + 1) * (accel + 1)) * 0.001f;
    float yaw = *(float *)(*stack - (count - 6));
    float pitch = *(float *)(*stack - (count - 7));
    BSObject *target = (BSObject *)*(*stack - (count - 8));
    int value = *(*stack - (count - 9));
    mech->SetMovementPath(path, flag1, flag2, velocity, acceleration,
                          yaw * 0.000291179429f, pitch * 0.000291179429f,
                          target, value, reverse);
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
}
