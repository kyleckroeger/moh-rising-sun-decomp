// AI-assisted reconstruction from GR8E69. See docs/research/mounted-ai.md.
#include "AIBehavior.h"
#include "TriggerObject.h"

float CalculateHeuristicForMMG(TriggerObject *trigger, CAIObject *object) {
    CVector3 position;
    trigger->GetPosition(position);
    float score = 0.0f;
    float distance = object->physics.position.Distance(position);
    if (distance > 25.0f)
        return score;
    if (!(distance <= 4.0f)) {
        CVector3 gun;
        trigger->GetPosition(gun);
        CAreaPathNode *node = AIPathFinding::GetClosestPathNode(gun, -1);
        if (node && node->ContainsPoint(gun))
            score = (25.0f - distance) * 1.76f + 31.0f;
    } else {
        score = 75.0f;
    }
    return score;
}
