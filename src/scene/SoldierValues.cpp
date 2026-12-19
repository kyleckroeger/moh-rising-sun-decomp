// AI-assisted reconstruction from GR8E69. See docs/SceneObjects.md.
#include "SceneObjects.h"
#include "ScriptRuntime.h"
#include "MathFun.h"
#include <string.h>

extern "C" float atan2f(float, float);
extern "C" float fmodf(float, float);
float MathFunAtan2F(float, float);
float MathFunNormalizeAngleNegativePiToPi(float);
float MathFunGetTiltAngleDiffNoRoll(CVector3 *, CVector3 *, CVector3 *, CVector3 *);
long long MathFunGetRandomPercent();
int MathFunTestPercent(long long, long long);

// Offsets relative to the soldier script payload, starting at BSGO_Soldier+0x14.
struct SoldierValues {
    unsigned char unknown_00[0x1c];
    int canEvade;
    unsigned char unknown_20[0x44 - 0x20];
    int dodgeLevel;
    unsigned char unknown_48[0x64 - 0x48];
    int value64;
    unsigned char unknown_68[0xb4 - 0x68];
    int needToReload;
    float storedTurnAngle;
};

static inline float MoveAngle(CAnimObject *object) {
    float angle = atan2f(-object->moveTarget.x, object->moveTarget.y) - object->yaw;
    // Preserve the original first comparison and repeated wrap for each bound.
    float upper = 3.14159274f;
    float lower = -3.14159274f;
    if (!(angle <= upper)) {
        do {
            angle -= 6.28318548f;
        } while (angle > upper);
    }
    if (!(angle >= lower)) {
        do {
            angle += 6.28318548f;
        } while (angle < lower);
    }
    return angle;
}

float CSoldierObject::GetValue(const char *name) {
    ISceneNode *self = (ISceneNode *)this;
    SoldierValues *data = (SoldierValues *)((BSObject *)self->GetScriptObject())->gameObject->GetScriptData();
    if (!strcmp(name, "TargetPanAngle")) {
        CVector3 position, target, right;
        self->GetPosition(position);
        ((CAIObject *)aiObject)->targeting.GetTargetGuessPosition(target);
        target -= position;
        self->GetRightward(right);
        float yaw = MathFunAtan2F(-right.y, right.x);
        float angle = MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(target.x, target.y) - yaw);
        angle *= 57.2957763671875f;
        if (!(angle <= 44.5f))
            angle = 44.5f;
        if (!(angle >= -44.5f))
            angle = -44.5f;
        return angle * (1.0f / 45.0f);
    }
    if (!strcmp(name, "TargetPitchAngle")) {
        CVector3 position, right, forward, target;
        self->GetPosition(position);
        self->GetRightward(right);
        self->GetForward(forward);
        ((CAIObject *)aiObject)->targeting.GetTargetGuessPosition(target);
        float angle = -MathFunGetTiltAngleDiffNoRoll(&position, &target, &right, &forward);
        angle *= 57.2957763671875f;
        if (!(angle <= 44.5f))
            angle = 44.5f;
        if (!(angle >= -44.5f))
            angle = -44.5f;
        return angle * (1.0f / 45.0f);
    }
    if (!strcmp(name, "TurnAngle")) {
        if (turnAnglePending) {
            turnAnglePending = 0;
            return fmodf(turnAngle, 3.14159274f);
        }
        CVector3 right, target, position;
        if (((CAIObject *)aiObject)->targeting.GetTargetGuessPosition(target)) {
            self->GetPosition(position);
            target -= position;
            self->GetRightward(right);
            float yaw = MathFunAtan2F(-right.y, right.x);
            return MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(target.x, target.y) - yaw);
        }
        return 0.0f;
    }
    if (!strcmp(name, "TurnAngleStored"))
        return data->storedTurnAngle;
    if (!strcmp(name, "NeedTurnToMovepoint")) {
        CVector3 position;
        self->GetPosition(position);
        if (position.DistanceSquared(((CAnimObject *)this)->moveTarget) < 0.25f)
            return 0.0f;
        float angle = MoveAngle((CAnimObject *)this);
        return (angle > 0.261799425f || angle < -0.261799425f) ? 1.0f : 0.0f;
    }
    if (!strcmp(name, "TurnAngleTowardMovePoint") || !strcmp(name, "TurnAngleToMovePoint"))
        return MoveAngle((CAnimObject *)this);
    if (!strcmp(name, "LipsynchBlendWeight"))
        return GetLipsynchBlendWeight();
    if (!strcmp(name, "CheckBackAway")) {
        long long chance = MathFunGetRandomPercent();
        if (data->canEvade && MathFunTestPercent(chance, 80) &&
            !(((CAIObject *)aiObject)->targeting.GetDistanceToTargetSquaredXYZReal() >= 5.0f) &&
            ((CAIObject *)aiObject)->PerformCollisionTest((ECollisionTestDirection)4, 2.5f,
                                                         (CAIObject::ECollisionTestStyle)3) != 0.0f)
            return 1.0f;
        return 0.0f;
    }
    // The caller must supply an AI object when the dodge reaches the collision test.
    if (!strcmp(name, "DoDodgeLeft") || !strcmp(name, "DoDodgeRight")) {
        if (!data->canEvade || (aiObject && ((CAIObject *)aiObject)->GetBehaviorCapability(Capability10)))
            return 0.0f;
        float chance;
        switch (data->dodgeLevel) {
        case 0:
        default:
            chance = 33.0f;
            break;
        case 1:
            chance = 66.0f;
            break;
        case 2:
            chance = 99.0f;
            break;
        }
        if (!(MathFunRandomReal(0.0f, 100.0f) >= chance)) {
            ECollisionTestDirection dir = (ECollisionTestDirection)2;
            if (!strcmp(name, "DoDodgeLeft"))
                dir = (ECollisionTestDirection)6;
            if (((CAIObject *)aiObject)->PerformCollisionTest(dir, 1.0f, (CAIObject::ECollisionTestStyle)3) == -1.0f &&
                ((CAIObject *)aiObject)->IsNearbyPositionOnAStarMesh(dir, 1.0f))
                return 1.0f;
        }
        return 0.0f;
    }
    if (!strcmp(name, "CollisionTestLeft")) {
        if (((CAIObject *)aiObject)->PerformCollisionTest((ECollisionTestDirection)6, 1.0f,
                                                        CAIObject::CollisionTestStyleDefault) == -1.0f)
            return 1.0f;
        return 0.0f;
    }
    if (!strcmp(name, "CollisionTestRight")) {
        if (((CAIObject *)aiObject)->PerformCollisionTest((ECollisionTestDirection)2, 1.0f,
                                                        CAIObject::CollisionTestStyleDefault) == -1.0f)
            return 1.0f;
        return 0.0f;
    }
    if (!strcmp(name, "NeedToReload"))
        return data->needToReload;
    if (!strcmp(name, "BoltAction"))
        return data->value64 == 2 ? 1.0f : 0.0f;
    if (!strcmp(name, "Japanese")) {
        if (japanese)
            return 1.0f;
        return 0.0f;
    }
    if (!strcmp(name, "MoveType"))
        return (unsigned int)((CAnimObject *)this)->locomotionType;
    return ((CAIObjectInterface *)aiObject)->GetAIValueByName(name);
}
