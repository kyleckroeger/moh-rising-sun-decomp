// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "SceneObjects.h"
#include "SceneNode.h"
#include "Weapon.h"
#include "AIBehavior.h"
#include "ScriptTimers.h"
#include "TriggerObject.h"

extern "C" int strcmp(const char *, const char *);
extern "C" float sqrtf(float);

static inline float Dot(const CVector3 &a, const CVector3 &b) {
    float dot = a.x * b.x;
    dot += a.y * b.y;
    dot += a.z * b.z;
    return dot;
}

float CCoverpointBehavior::GetAIValueByName(const char *name) {
    if (!strcmp(name, "CoverpointPeek")) {
        switch (coverPoint->GetStyle()) {
        case 1:
            return 0.0f;
        case 2:
            return 1.0f;
        case 3:
            return 2.0f;
        case 4:
            return 3.0f;
        case 5:
            return 4.0f;
        default:
            return 3.0f;
        }
    }
    if (!strcmp(name, "CoverpointDirection")) {
        CVector3 delta, forward, right, position;
        ((CAIObjectInterface *)aiObject)->GetSceneNode()->GetForward(forward);
        ((CAIObjectInterface *)aiObject)->GetSceneNode()->GetRightward(right);
        ((CAIObjectInterface *)aiObject)->GetSceneNode()->GetPosition(position);
        ((TriggerObject *)coverPoint)->GetPosition(delta);
        delta -= position;
        float length = sqrtf(delta.LengthSquared());
        if (length != 0.0f)
            delta *= 1.0f / length;
        float facing = Dot(forward, delta);
        float side = Dot(right, delta);
        // Keep both signed thresholds and the branch order in the executable.
        if (!(side >= 0.7071f))
            return 3.0f;
        if (!(side <= -0.7071f))
            return 2.0f;
        if (!(facing < 0.0f))
            return 0.0f;
        return 1.0f;
    }
    return 0.0f;
}
