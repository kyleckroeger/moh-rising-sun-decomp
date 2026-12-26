// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"

extern int g_bTeamDM;
extern "C" float sqrtf(float);

static inline void Subtract(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    out.x = a.x - b.x;
    out.y = a.y - b.y;
    out.z = a.z - b.z;
}

static inline void Cross(CVector3 &out, const CVector3 &a, const CVector3 &b) {
    CVector3 tmp;
    tmp.Set(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
    out.Set(tmp.x, tmp.y, tmp.z);
}

int CBotObject::TeammateInLOF(bool checkTarget) {
    static float MIN_DIST_FROM_LOF = 0.75f;
    float threshold = MIN_DIST_FROM_LOF;
    forceCoverMove = 0;
    if (!g_bTeamDM || !enemyInView)
        return 0;
    int team = ((IMovingSceneNode *)this)->GetTeam();
    for (unsigned int i = 0; i < (unsigned int)g_BotMan.enemyCount; ++i) {
        CAIObject *other = g_BotMan.enemies[i];
        if (other == aiObject || other->team != team)
            continue;
        CVector3 origin, teammate, target;
        teammate = other->physics.position;
        ((ISceneNode *)this)->GetPosition(origin);
        target = enemyInView->position;
        CVector3 line, offset;
        Subtract(line, target, origin);
        Subtract(offset, teammate, origin);
        if (checkTarget) {
            CVector3 point;
            aiObject->targeting.GetModifiedTargetPosition(point);
            if (teammate.DistanceSquared(point) < 100.0f)
                return 1;
        }
        if (line.x * offset.x + line.y * offset.y <= 0.0f)
            continue;
        CVector3 beyond;
        Subtract(beyond, teammate, target);
        if (beyond.x * line.x + beyond.y * line.y >= 0.0f)
            continue;
        CVector3 cross;
        Cross(cross, offset, line);
        float length = sqrtf(line.LengthSquared());
        if (length != 0.0f && sqrtf(cross.LengthSquared()) / length < threshold) {
            forceCoverMove = 1;
            return 1;
        }
    }
    return 0;
}
