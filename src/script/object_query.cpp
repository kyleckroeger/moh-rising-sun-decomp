// AI-assisted partial reconstruction from GR8E69. See docs/Script.md.
#include "ScriptRuntime.h"
#include "SceneNode.h"
#include "SceneObjects.h"
#include "AITargeting.h"
#include "AIMovement.h"
#include "AIFilterGlobal.h"
#include "MathFun.h"

extern "C" float sqrtf(float);
extern int g_bInMultiplayerMode, g_bCoopMultiplayer;
float MathFunGetTiltAngleDiffNoRoll(CVector3 *, CVector3 *, CVector3 *, CVector3 *);
float MathFunAtan2F(float, float);
void MathFunRotateAboutZ(float *, float *, float);
float MathFunNormalizeAngleNegativePiToPi(float);

// Property names also emitted by other fragments of bsbifunc.cpp.
// Character arrays keep them out of the local pool of numeric constants.
static const char hitPoints[] __attribute__((section(".rodata.hp"), aligned(4))) =
    { 'H', 'i', 't', 'P', 'o', 'i', 'n', 't', 's', 0 };
static const char team[] __attribute__((section(".rodata.team_field"), aligned(4))) =
    { 'T', 'e', 'a', 'm', 0 };
static const char id[] __attribute__((section(".rodata.id_field"), aligned(4))) =
    { 'I', 'D', 0 };
static const char retriggerTime[] __attribute__((section(".rodata.retrigger_time"), aligned(4))) =
    { 'R', 'e', 't', 'r', 'i', 'g', 'g', 'e', 'r', 'T', 'i', 'm', 'e', 0 };

static const char retrigger[] __attribute__((section(".rodata.retrigger"), aligned(4))) =
    { 'R', 'e', 't', 'r', 'i', 'g', 'g', 'e', 'r', 0 };

static const char destroyHidden[] __attribute__((section(".rodata.destroy_hidden"), aligned(4))) =
    { 'N', 'o', 'n', 'V', 'i', 's', 'D', 'e', 's', 't', 'r', 'u', 'c', 't', 0 };

static const char destroyTime[] __attribute__((section(".rodata.destroy_time"), aligned(4))) =
    { 'N', 'o', 'n', 'V', 'i', 's', 'D', 'e', 's', 't', 'r', 'u', 'c', 't', 'T', 'i', 'm', 'e', 0 };

static inline void ResolveTarget(BSObject *target, BSGO_Basic *&game, ISceneNode *&node) {
    if (target)
        game = target->gameObject.Get();
    if (game)
        node = game->GetSceneNode();
}

// Inferred: heights are read through an indexed component, x and y by name.
static inline float Component(const CVector3 &v, int i) { return (&v.x)[i]; }

static inline void Difference(CVector3 &to, const CVector3 &a, const CVector3 &b) {
    to.Set(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline void Normalize(CVector3 &v) {
    float length = sqrtf(v.LengthSquared());
    if (length != 0.0f)
        v *= 1.0f / length;
}

static inline float Pan(CVector3 &right, CVector3 &delta) {
    float heading = MathFunAtan2F(-right.y, right.x);
    return MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(delta.x, delta.y) - heading);
}

static inline BSObject *FirstPlayerScript() {
    return (BSObject *)((ISceneNode *)g_scene.GetPlayer(0))->GetScriptObject();
}

void GetObjInfo(int kind, BSObject *target, float input, ISceneNode *self, bool &isFloat, int &integer, float &real) {
    CVector3 origin;
    CAIObject *ai = 0;
    BSGO_Basic *game = 0;
    ISceneNode *node = 0;
    CVector3 point, position;
    float dx, dy, dz; // Shared by the distance selectors.
    if (self)
        ai = self->GetAIObject();

    switch (kind) {
    case 1:
        integer = (int)FirstPlayerScript();
        break;
    case 2:
        integer = (int)g_pBSObject;
        break;
    case 3:
        if (target)
            integer = (int)ai->targeting.GetTargetScript();
        break;
    case 4:
        return;
    case 10:
        // The original calls GetSceneNode twice when a game object exists.
        ResolveTarget(target, game, node);
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        GetScriptPosition(g_pBSObject, self, origin);
        dx = origin.x - point.x;
        dy = origin.y - point.y;
        isFloat = true;
        real = sqrtf(dx * dx + dy * dy);
        break;
    case 11:
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        GetScriptPosition(g_pBSObject, self, origin);
        origin -= point;
        isFloat = true;
        real = sqrtf(origin.LengthSquared());
        break;
    case 12:
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        GetScriptPosition(g_pBSObject, self, origin);
        dx = origin.x - point.x;
        dy = origin.y - point.y;
        isFloat = true;
        real = dx * dx + dy * dy;
        break;
    case 73:
        GetScriptPosition(FirstPlayerScript(), 0, point);
        GetScriptPosition(g_pBSObject, self, origin);
        dx = origin.x - point.x;
        dy = origin.y - point.y;
        isFloat = true;
        real = dx * dx + dy * dy;
        break;
    case 13:
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        GetScriptPosition(g_pBSObject, self, origin);
        dx = origin.x - point.x;
        dy = origin.y - point.y;
        isFloat = true;
        dz = Component(origin, 2) - Component(point, 2);
        real = dx * dx + dy * dy + dz * dz;
        break;
    case 14: {
        ResolveTarget(target, game, node);
        CVector3 right;
        self->GetPosition(origin);
        GetScriptPosition(target, node, point);
        self->GetRightward(right);
        float angle = MathFunGetPanAngleDiffNoRoll(&origin, &point, &right);
        isFloat = true;
        real = angle;
        break;
    }
    case 15: {
        ResolveTarget(target, game, node);
        CVector3 right, front;
        self->GetPosition(origin);
        GetScriptPosition(target, node, point);
        self->GetRightward(right);
        self->GetForward(front);
        float angle = MathFunGetTiltAngleDiffNoRoll(&origin, &point, &right, &front);
        isFloat = true;
        real = angle;
        break;
    }
    case 16:
        ResolveTarget(target, game, node);
        self->GetPosition(origin);
        GetScriptPosition(target, node, point);
        isFloat = true;
        real = Component(point, 2) - Component(origin, 2);
        break;
    case 17: {
        CVector3 right, guess;
        self->GetAIObject()->targeting.GetTargetGuessPosition(guess);
        self->GetPosition(origin);
        guess -= origin;
        self->GetRightward(right);
        float angle = Pan(right, guess);
        isFloat = true;
        real = angle;
        break;
    }
    case 18: {
        CVector3 right, forward, guess;
        self->GetAIObject()->targeting.GetTargetGuessPosition(guess);
        self->GetPosition(origin);
        self->GetRightward(right);
        float heading = MathFunAtan2F(-right.y, right.x);
        self->GetForward(forward);
        MathFunRotateAboutZ(&forward.x, &forward.y, -heading);
        guess -= origin;
        MathFunRotateAboutZ(&guess.x, &guess.y, -MathFunAtan2F(guess.x, guess.y));
        float pitch = MathFunAtan2F(-forward.z, forward.y);
        float angle = MathFunNormalizeAngleNegativePiToPi(MathFunAtan2F(-guess.z, guess.y) - pitch);
        isFloat = true;
        real = angle;
        break;
    }
    case 20: {
        CVector3 right;
        BSObject *script = (BSObject *)self->GetScriptObject();
        AIScriptDataView *data = (AIScriptDataView *)script->gameObject->GetScriptData();
        self->GetPosition(origin);
        point.x = data->movePoint.x;
        point.y = data->movePoint.y;
        point.z = data->movePoint.z;
        point -= origin;
        self->GetRightward(right);
        float angle = Pan(right, point);
        isFloat = true;
        real = angle;
        break;
    }
    case 21: {
        CVector3 right;
        ai->locomotion.GetCurrentObjectivePosition(position);
        self->GetPosition(origin);
        position -= origin;
        self->GetRightward(right);
        float angle = Pan(right, position);
        isFloat = true;
        real = angle;
        break;
    }
    case 23:
        integer = 0;
        ResolveTarget(target, game, node);
        if (node) {
            self->GetPosition(point);
            CVector3 from(point);
            node->GetPosition(point);
            position = point;
            from.z += input;
            position.z += 0.8f;
            integer = CAIFilterGlobal::CheckVisionLineToEnvironment(from, position, self, 0) ^ 1;
        }
        break;
    case 24:
        real = 0.0f;
        isFloat = true;
        if (ai->targeting.IsLastSeenTargetPositionSet()) {
            CAITarget current = ai->targeting.GetTarget();
            if (current.HasTarget()) {
                ai->targeting.GetLastSeenTargetPosition(position);
                origin.Set(position.x, position.y, position.z);
                point = current.GetPosition();
                origin -= point;
                real = sqrtf(origin.LengthSquared());
            }
        }
        break;
    case 25:
        integer = 0;
        if (self->AsSoldierObject() && ai->targeting.IsLastSeenTargetPositionSet()) {
            CAITarget current = ai->targeting.GetTarget();
            ai->targeting.GetLastSeenTargetPosition(position);
            integer = ((CAIObjectInterface *)ai)->IsObjectInLineOfSight(position, input, false, &current);
        }
        break;
    case 26:
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        position = point;
        integer = ((CAIObjectInterface *)ai)->IsObjectInLineOfSight(position, input, false, 0);
        break;
    case 27:
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        position = point;
        integer = ai->IsObjectInFieldOfView(position, input, 50.0f, false, 0);
        break;
    case 28:
        ResolveTarget(target, game, node);
        GetScriptPosition(target, node, point);
        position = point;
        integer = ai->IsObjectInFieldOfView(position, input, 50.0f, false, 0);
        break;
    case 29:
        // These two selectors take an actual scene node in the target slot.
        if (target) {
            ((ISceneNode *)target)->GetPosition(point);
            position = point;
            integer = ai->IsObjectInFieldOfView(position, input, 0.87266469f, false, 0);
        } else
            integer = 0;
        break;
    case 30:
        if (target) {
            ((ISceneNode *)target)->GetPosition(point);
            position = point;
            integer = ai->IsObjectReachable(position);
        } else
            integer = 0;
        break;
    case 35:
        ResolveTarget(target, game, node);
        if (node) {
            CVector3 other, delta, forward;
            if (self)
                self->GetPosition(origin);
            else if (g_pBSObject && g_pBSObject->nativeObject)
                g_pBSObject->nativeObject->GetPosition(origin);
            node->GetForward(forward);
            node->GetPosition(other);
            Difference(delta, origin, other);
            Normalize(delta);
            real = delta.x * forward.x + delta.y * forward.y;
            isFloat = true;
        } else {
            isFloat = true;
            real = 0.0f;
        }
        break;
    case 36:
        return;
    case 37: {
        ResolveTarget(target, game, node);
        CVector3 forward, other, delta;
        self->GetForward(forward);
        self->GetPosition(origin);
        GetScriptPosition(target, node, point);
        // GR8E69 reads a different local from the vector just filled.
        // Only the homogeneous component of 'other' has been initialized.
        Difference(delta, other, origin);
        integer = delta.x * forward.x + delta.y * forward.y < 0.0f;
        break;
    }
    case 38: {
        ResolveTarget(target, game, node);
        CVector3 other, delta, right;
        node->GetRightward(right);
        self->GetPosition(origin);
        GetScriptPosition(target, node, other);
        Difference(delta, origin, other);
        Normalize(delta);
        real = delta.x * right.x + delta.y * right.y;
        isFloat = true;
        break;
    }
    case 44: {
        target = FirstPlayerScript();
        if (target) {
            float *hp = (float *)target->gameObject->GetScriptData();
            if (hp)
                real = *hp;
        }
        isFloat = true;
        break;
    }
    case 45: {
        target = FirstPlayerScript();
        if (target)
            real = target->nativeObject->GetInt(hitPoints);
        isFloat = true;
        break;
    }
    case 39:
    case 40:
    case 41:
    case 42:
    case 43:
        // Selectors with no action. The compare tree needs one range between
        // 38 and 44; its exact bounds are inferred.
        return;
    case 50:
    case 51:
        return;
    case 60:
        if (target) {
            if (g_bInMultiplayerMode || g_bCoopMultiplayer) {
                if (target->gameObject && target->gameObject->GetSceneNode() &&
                    target->gameObject->GetSceneNode()->AsPlayerObject())
                    integer = 1;
                else
                    integer = 0;
            } else
                integer = target == FirstPlayerScript();
        }
        break;
    case 61:
        if (target->gameObject)
            integer = target->gameObject->GetSceneNode()->GetAIObject()->team == 1;
        else
            integer = target->nativeObject->GetInt(team) == 1;
        break;
    case 62:
        if (target->gameObject)
            integer = target->gameObject->GetSceneNode()->GetAIObject()->team == 2;
        else
            integer = target->nativeObject->GetInt(team) == 2;
        break;
    case 63:
        if (target->gameObject)
            integer = target->gameObject->GetSceneNode()->GetAIObject()->team == 0;
        else
            integer = target->nativeObject->GetInt(team) == 0;
        break;
    case 64:
        if (target)
            integer = target->nativeObject->GetInt(id);
        break;
    case 65:
        if (target->gameObject && target->gameObject->GetSceneNode() &&
            target->gameObject->GetSceneNode()->GetAIObject())
            integer = target->gameObject->GetSceneNode()->GetAIObject()->team == 0;
        else
            integer = target->nativeObject->GetInt(team) == 0;
        break;
    case 66:
        if (target)
            integer = target->nativeObject->GetBool(retrigger);
        break;
    case 67:
        if (target)
            integer = target->nativeObject->GetInt(retriggerTime);
        break;
    case 68:
        if (target)
            integer = target->nativeObject->GetBool(destroyHidden);
        break;
    case 69:
        if (target)
            integer = target->nativeObject->GetInt(destroyTime);
        break;
    case 70:
        if (target)
            integer = target->nativeObject->GetInt(hitPoints);
        break;
    case 71:
        if (target)
            integer = target->nativeObject->GetInt(hitPoints);
        break;
    case 72:
        if (target && target->gameObject)
            integer = (int)target->gameObject->GetSceneNode();
        break;
    case 80:
        if (target) {
            real = sqrtf(target->gameObject->GetSceneNode()->AsStaticObject()->velocity.LengthSquared());
            isFloat = true;
        }
        break;
    }
}
