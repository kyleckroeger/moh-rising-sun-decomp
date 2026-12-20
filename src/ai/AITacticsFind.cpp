// AI-assisted reconstruction from GR8E69. See docs/research/mounted-ai.md.
#include "AITargeting.h"

int CAITactics::FindTacticalPoint(CVector3 *out, float distance) {
    static float offsets[8][2] = {
        {1.0f, 0.0f}, {0.707f, 0.707f}, {0.0f, 1.0f}, {-0.707f, 0.707f},
        {-1.0f, 0.0f}, {-0.707f, -0.707f}, {0.0f, -1.0f}, {0.707f, -0.707f}
    };
    CVector3 bestPoint;
    CVector3 origin = physics->position;
    float worst = 310.0f;
    float best = GetTacticalPositionScore(origin, distance);
    float initial = best;
    float (*step)[2] = offsets;
    for (int i = 8; i; --i, ++step) {
        CVector3 offset;
        offset.x = (*step)[0] * distance;
        offset.y = (*step)[1] * distance;
        offset.z = 0.8f;
        CVector3 point(origin.x + offset.x, origin.y + offset.y, origin.z + offset.z);
        float score = GetTacticalPositionScore(point, distance);
        if (!(score <= best) && !(score <= 0.0f)) {
            best = score;
            bestPoint = point;
        }
        if (!(score >= worst))
            worst = score;
    }
    int found = 0;
    if (!(best <= 0.0f))
        found = best > initial;
    if (found)
        *out = bestPoint;
    return found;
}
