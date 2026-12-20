// AI-assisted reconstruction from GR8E69. See docs/research/mounted-ai.md.
#include "AIBehavior.h"
#include "TriggerObject.h"
#include "ScriptRuntime.h"
#include "AIFilterGlobal.h"
#include "SceneNode.h"
#include "CMatrix.h"

extern int g_NumPlayers;
extern "C" float cosf(float);
bool CanClaimMMG(TriggerObject *, CAIObject *);
extern "C" float sqrtf(float);

static inline void Normalize(CVector3 &vector) {
    float length = sqrtf(vector.LengthSquared());
    if (length != 0.0f)
        vector *= 1.0f / length;
}

static inline void Direction(CVector3 &direction, const CVector3 &to, const CVector3 &from) {
    direction.x = to.x - from.x;
    direction.y = to.y - from.y;
    direction.z = to.z - from.z;
    Normalize(direction);
}

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float dot = a.x * b.x + a.y * b.y;
    dot += a.z * b.z;
    return dot;
}

int CMountedMachineGunBehavior::ShouldILeaveMMG(CAIObject *object) {
    CAITarget target = object->targeting.GetTarget();
    if (!CanClaimMMG(gunScript->nativeObject, object) || hitFromBehind)
        return 1;
    CVector3 forward;
    {
        TriggerObject *trigger = gunScript->nativeObject;
        CMatrix storage;
        CMatrix &matrix = storage;
        if (!CMatrix::s_ClassInit)
            CMatrix::InitClass();
        trigger->GetMatrix(matrix);
        forward = storage.GetFront();
    }
    Normalize(forward);
    CVector3 position;
    gunScript->nativeObject->GetPosition(position);
    if (target.HasTarget()) {
        CVector3 direction;
        Direction(direction, target.GetPosition(), position);
        float angle = maxHorizontalAngle + 0.2617994249f;
        if (Dot(direction, forward) < cosf(maxHorizontalAngle)) {
            field3c = 0.0f;
            field44 = 0;
            return 1;
        }
        if (!(Dot(direction, forward) >= cosf(angle))) {
            if (field44) {
                if (!(field3c <= g_aigAIFilterGlobalObject.time))
                    return 1;
            } else {
                field44 = 1;
                field3c = g_aigAIFilterGlobalObject.time + 4.0f;
            }
        }
    }
    if (aiObject->IsValidTargetTeam(1)) {
        for (int i = 0; i < g_NumPlayers; ++i) {
            ISceneNode *player = (ISceneNode *)g_scene.GetPlayer(i);
            CVector3 point;
            player->GetPosition(point);
            CVector3 direction;
            direction.x = point.x - position.x;
            direction.y = point.y - position.y;
            direction.z = point.z - position.z;
            // GR8E69 tests the player position here, then normalizes the offset.
            if (!(sqrtf(point.LengthSquared()) >= 5.0f)) {
                Normalize(direction);
                float angle = maxHorizontalAngle + 0.7853982449f;
                if (Dot(direction, forward) < cosf(maxHorizontalAngle)) {
                    field3c = 0.0f;
                    field44 = 0;
                    return 1;
                }
                if (!(Dot(direction, forward) >= cosf(angle))) {
                    if (field44) {
                        if (!(field3c <= g_aigAIFilterGlobalObject.time))
                            return 1;
                    } else {
                        field44 = 1;
                        field3c = g_aigAIFilterGlobalObject.time + 4.0f;
                    }
                }
            }
        }
    }
    return 0;
}
