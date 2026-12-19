// Codex-assisted adaptation from Frontline src/game/bsbifunc.cpp (CC0).
// See docs/research/frontline-scripts.md for GR8E69 differences.
#include "ScriptBuiltins.h"
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "TriggerObject.h"
#include "CMatrix.h"
#include <stdio.h>

extern TriggerObject g_pTriggerObjects[];
extern "C" float sqrtf(float);
float MathFunAtan2F(float, float);
float MathFunNormalizeAngleNegativePiToPi(float);

static const char retriggerTime[]
    __attribute__((section(".rodata.retrigger_time"), aligned(4))) = {
        'R', 'e', 't', 'r', 'i', 'g', 'g', 'e', 'r', 'T', 'i', 'm', 'e', 0
    };

void BIFunc_GetWayPointInfo(int **stack, void *) {
    int count = g_pBuiltInFunctions[g_iCurrentBIFIndex].argumentCount;
    int arg = *(*stack - (count - 1));
    int type = *(*stack - (count - 2));
    int info = *(*stack - (count - 3));
    int result = 0;
    TriggerObject *waypoint = 0;
    switch (type) {
    case 0:
        waypoint = &g_pTriggerObjects[arg];
        break;
    case 1:
        waypoint = (arg ? (BSObject *)arg : g_pBSObject)->nativeObject;
        break;
    }
    switch (info) {
    case 0: {
        CVector3 direction, front, right, position;
        g_pBSObject->gameObject->GetSceneNode()->GetForward(front);
        g_pBSObject->gameObject->GetSceneNode()->GetRightward(right);
        g_pBSObject->gameObject->GetSceneNode()->GetPosition(position);
        waypoint->GetPosition(direction);
        direction -= position;
        float length = sqrtf(direction.LengthSquared());
        if (length != 0.0f)
            direction *= 1.0f / length;
        CVector3 *unit = &direction;
        float ahead = front.x * unit->x + front.y * unit->y + front.z * unit->z;
        float side = right.x * unit->x + right.y * unit->y + right.z * unit->z;
        // Keep the original threshold order and unordered comparisons.
        if (!(side >= 0.7071f))
            result = 3;
        else if (!(side <= -0.7071f))
            result = 2;
        else
            result = ahead < 0.0f;
        break;
    }
    case 1: {
        CVector3 direction, position;
        waypoint->GetPosition(direction);
        g_pBSObject->gameObject->GetSceneNode()->GetPosition(position);
        direction -= position;
        float distance = sqrtf(direction.LengthSquared());
        result = *(volatile int *)&distance;
        break;
    }
    case 2: {
        CVector3 direction, front, right, position;
        g_pBSObject->gameObject->GetSceneNode()->GetPosition(position);
        waypoint->GetPosition(direction);
        direction -= position;
        g_pBSObject->gameObject->GetSceneNode()->GetForward(front);
        g_pBSObject->gameObject->GetSceneNode()->GetRightward(right);
        CVector3 *dir = &direction;
        dir->z = 0.0f;
        float ahead = dir->x * front.x + dir->y * front.y;
        float side = dir->x * right.x + dir->y * right.y;
        float angle = MathFunAtan2F(side, ahead);
        result = *(volatile int *)&angle;
        break;
    }
    case 7:
        // This query always uses the raw script argument.
        result = IsMGUsed(((BSObject *)arg)->nativeObject);
        break;
    case 8:
        result = waypoint ? waypoint->GetInt(retriggerTime) : 0;
        break;
    case 9: {
        CMatrix matrix;
        CMatrix *orientation = &matrix;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        CVector3 inverse, position, cover;
        waypoint->GetMatrix(*orientation);
        waypoint->GetPosition(cover);
        g_pBSObject->gameObject->GetSceneNode()->GetPosition(position);
        position.x -= cover.x;
        position.y -= cover.y;
        position.z = -cover.z;
        inverse = matrix.GetFront();
        inverse.x = -inverse.x;
        inverse.y = -inverse.y;
        inverse.z = 0.0f;
        float coverAngle = MathFunAtan2F(inverse.x, inverse.y);
        float targetAngle = MathFunAtan2F(position.x, position.y);
        float diff = MathFunNormalizeAngleNegativePiToPi(targetAngle - coverAngle);
        if (!(diff <= 1.5707964f))
            diff = 1.5707964f;
        if (!(diff >= -1.5707964f))
            diff = -1.5707964f;
        printf("******WAYPOINTINFO_TARGET_ANGLE_TO_COVER *****\n");
        printf("CoverInvAngle: %f, CoverToTargAngle: %f, AngleDiff: %f\n", coverAngle, targetAngle, diff);
        result = *(volatile int *)&diff;
        break;
    }
    }
    *stack -= g_pBuiltInFunctions[g_iCurrentBIFIndex].stackAdjustment;
    **stack = result;
}
