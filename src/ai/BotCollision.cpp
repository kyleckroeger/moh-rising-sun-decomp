// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "CameraShake.h"
#include "SceneObjects.h"
#include "Volume.h"

extern int g_bTeamDM;

static inline bool IsTeammate(CBotObject *bot, CAIObject *ai) {
    int team = ((IMovingSceneNode *)bot)->GetTeam();
    return ai->team == team;
}

void CBotObject::OnCollision(const CCollision &collision) {
    ISceneNode *other = (ISceneNode *)(collision.first == this ? collision.second : collision.first);
    if (!fireBlockState && other->GetCollisionId() != 0)
        return;
    if (other->AsBotObject() && !other->AsBotObject()->fireBlockState)
        return;
    if (other->GetCollisionId() == 14) {
        HitPickup((CStaticObject *)other);
        return;
    }

    CAIObject *actor = 0;
    if (other->AsPlayerObject())
        actor = other->AsPlayerObject()->aiObject;
    else if (other->AsBotObject())
        actor = other->AsBotObject()->aiObject;
    if (actor) {
        recoveryCountdown = 3;
        collisionAI = actor;
        if (!g_bTeamDM || !IsTeammate(this, actor)) {
            for (unsigned int i = 0; i < 8; ++i) {
                if (actor == GetEnemyAI(i)) {
                    CVector3 where, origin;
                    ((ISceneNode *)this)->GetPosition(where);
                    other->GetPosition(origin);
                    EnemyInfo *info = GetpEnemyInfo(i);
                    info->ai = actor;
                    info->position = origin;
                    info->lastSeenTime = GetClock();
                    info->inView = false;
                    info->distance = where.Distance(origin);
                    if (!(info->damage >= 2.5f))
                        info->damage = 2.5f;
                }
            }
        }
    }
    ((CSoldierObject *)this)->CSoldierObject::OnCollision(collision);
}
