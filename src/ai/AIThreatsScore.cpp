// AI-assisted reconstruction from GR8E69. See docs/research/mounted-ai.md.
#include "AITargeting.h"

float GetScoreStartByType(CAIThreat::ThreatType);

static inline float ThreatDistance(const CVector3 &eye, const CAIThreatEvaluation::ThreatInfo &info) {
    return eye.DistanceSquared(info.threat.position);
}

void CAIThreatEvaluation::ScoreInitialThreat(int index) {
    const float maximum = 10000.0f;
    slots[index].score = GetScoreStartByType(slots[index].threat.type);
    if (!slots[index].threat.directed && !(slots[index].score <= 2.0f))
        slots[index].score = 2.0f;
    float distance = ThreatDistance(physics->position, slots[index]);
    if (!(distance <= maximum))
        distance = maximum;
    slots[index].score += distance * 0.0001f;
}
