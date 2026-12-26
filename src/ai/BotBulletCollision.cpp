// AI-assisted reconstruction from GR8E69. See docs/Behaviors.md.
#include "AIBot.h"
#include "Bullet.h"
#include "CameraShake.h"
#include "SceneObjects.h"
#include "GameSettings.h"

extern int g_bTeamDM;
extern float s_Damage;
extern "C" float sqrtf(float);

void CBotObject::HandleBulletCollision(CBullet *bullet, const CCollision &collision) {
    static float MY_DRATE_FACTOR = 1.0f;
    static float MY_DAMAGE_RATE_MAX = 10.0f;
    static float ENEMY_DRATE_FACTOR = 0.5f;
    static float ENEMY_DAMAGE_RATE_MAX = 4.0f;
    ((CSoldierObject *)this)->CSoldierObject::HandleBulletCollision(bullet, collision);
    CVector3 origin;
    ISceneNode *source = bullet->GetFiredBy();
    source->GetPosition(origin);
    float damage = sqrtf(s_Damage);
    field1e70 += damage * MY_DRATE_FACTOR;
    if (!(field1e70 <= MY_DAMAGE_RATE_MAX))
        field1e70 = MY_DAMAGE_RATE_MAX;
    if (!(field1e74 > 0.0f)) {
        float delay = (1.0f - character.field44) * 8.0f;
        field1e74 = GetClock() + delay * delay;
    }

    CAIObject *attacker = 0;
    if (source->AsPlayerObject())
        attacker = source->AsPlayerObject()->aiObject;
    else if (source->AsBotObject())
        attacker = source->AsBotObject()->aiObject;
    if (attacker) {
        for (unsigned int i = 0; i < 8; ++i) {
            if (attacker == GetEnemyAI(i)) {
                CVector3 where;
                ((ISceneNode *)this)->GetPosition(where);
                EnemyInfo *info = GetpEnemyInfo(i);
                info->ai = attacker;
                info->position = origin;
                info->lastSeenTime = GetClock();
                info->inView = false;
                info->distance = where.Distance(origin);
                info->damage += damage * ENEMY_DRATE_FACTOR;
                if (!(info->damage <= ENEMY_DAMAGE_RATE_MAX))
                    info->damage = ENEMY_DAMAGE_RATE_MAX;
                break;
            }
        }
        if (!g_bTeamDM || ((IMovingSceneNode *)this)->GetTeam() != attacker->team) {
            eventCount = 1;
            if (!enemyInView)
                SetLookTarget(origin);
        }
    }
    for (int i = 0; i < g_GameSettings.profile->players[0].unknown_2[0]; ++i) {
        CBotObject *bot = g_BotMan.bots[i];
        if (bot->aiObject == attacker)
            bot->attributesB[0] += 1.0f;
    }
}
